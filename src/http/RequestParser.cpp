#include "../../includes/http/RequestParser.hpp"
#include <limits>

static const std::size_t MAX_REQUEST_LINE_LENGTH = 8192;
static const std::size_t MAX_HEADER_SIZE = 8192;

static void normalizePath(std::string &path)
{
    std::string normalized;
    for (std::size_t i = 0; i < path.length(); ++i)
    {
        if (path[i] == '/' && !normalized.empty() &&
            normalized[normalized.length() - 1] == '/')
            continue;
        normalized += path[i];
    }
    path = normalized;
}

static int hexValue(char value)
{
    if (value >= '0' && value <= '9')
        return value - '0';
    if (value >= 'a' && value <= 'f')
        return value - 'a' + 10;
    if (value >= 'A' && value <= 'F')
        return value - 'A' + 10;
    return -1;
}

static bool decodePath(std::string &path)
{
    std::string decoded;
    for (std::size_t i = 0; i < path.length(); ++i)
    {
        if (path[i] != '%')
        {
            decoded += path[i];
            continue;
        }
        if (i + 2 >= path.length())
            return false;
        int high = hexValue(path[i + 1]);
        int low = hexValue(path[i + 2]);
        if (high < 0 || low < 0)
            return false;
        decoded += static_cast<char>((high << 4) | low);
        i += 2;
    }
    path = decoded;
    return true;
}

static bool contentTypeAllowed(const ClientContext &client)
{
    const std::string *content_type = NULL;
    std::map<std::string, std::string>::const_iterator header =
        client.headers.find("Content-Type");
    if (header == client.headers.end())
        header = client.headers.find("content-type");
    if (header == client.headers.end())
        return true;
    content_type = &header->second;

    size_t longest_match = 0;
    const LocationConfig *matched = NULL;
    for (size_t i = 0; i < client.Config.locations.size(); ++i)
    {
        const std::string &location = client.Config.locations[i].path;
        bool matches = client.path.find(location) == 0;
        if (matches && location != "/" && location[location.length() - 1] != '/' &&
            client.path.length() > location.length() &&
            client.path[location.length()] != '/')
            matches = false;
        if (matches && location.length() > longest_match)
        {
            longest_match = location.length();
            matched = &client.Config.locations[i];
        }
    }
    if (matched == NULL || matched->allowed_content_types.empty())
        return true;

    std::string media_type = *content_type;
    size_t parameter = media_type.find(';');
    if (parameter != std::string::npos)
        media_type.resize(parameter);
    while (!media_type.empty() && media_type[media_type.length() - 1] == ' ')
        media_type.resize(media_type.length() - 1);
    for (size_t i = 0; i < matched->allowed_content_types.size(); ++i)
    {
        if (media_type == matched->allowed_content_types[i])
            return true;
    }
    return false;
}

static size_t requestBodyLimit(const ClientContext &client)
{
    size_t limit = client.Config.client_max_body_size;
    size_t longest_match = 0;

    for (size_t i = 0; i < client.Config.locations.size(); ++i)
    {
        const std::string &extension = client.Config.locations[i].cgi_ext;
        if (!extension.empty() && client.path.length() >= extension.length() &&
            client.path.substr(client.path.length() - extension.length()) == extension)
            return 0;

        const std::string &location = client.Config.locations[i].path;
        bool matches = client.path.find(location) == 0;
        if (matches && location != "/" &&
            location[location.length() - 1] != '/' &&
            client.path.length() > location.length() &&
            client.path[location.length()] != '/')
            matches = false;
        if (matches && location.length() > longest_match)
        {
            longest_match = location.length();
            if (client.Config.locations[i].client_max_body_size > 0)
                limit = client.Config.locations[i].client_max_body_size;
        }
    }
    return limit;
}

RequestParser::RequestParser(const std::string &request) : _raw_request(request), _is_valid(true)
{
}

RequestParser::~RequestParser() {}

Result RequestParser::parseChunkedBody(ClientContext &client, std::size_t body_start)
{
    if (!client.chunked_body_initialized)
    {
        client.chunk_parse_position = body_start;
        client.pending_chunk_size = 0;
        client.chunk_data_pending = false;
        client.chunked_body_initialized = true;
        client.request_body.clear();
    }

    size_t body_limit = requestBodyLimit(client);

    while (true)
    {
        if (client.chunk_data_pending)
        {
            if (client.chunk_parse_position + client.pending_chunk_size + 2 >
                _raw_request.length())
                return PARSE_INCOMPLETE;

            std::size_t data_end = client.chunk_parse_position + client.pending_chunk_size;
            if (_raw_request[data_end] != '\r' || _raw_request[data_end + 1] != '\n')
            {
                _is_valid = false;
                client.status_code = 400;
                return PARSE_ERROR;
            }
            client.request_body.append(_raw_request.substr(
                client.chunk_parse_position, client.pending_chunk_size));
            client.chunk_parse_position = data_end + 2;
            client.pending_chunk_size = 0;
            client.chunk_data_pending = false;
            continue;
        }

        std::size_t line_end = _raw_request.find("\r\n", client.chunk_parse_position);
        if (line_end == std::string::npos)
            return PARSE_INCOMPLETE;

        std::string hex_size_str = _raw_request.substr(
            client.chunk_parse_position, line_end - client.chunk_parse_position);
        size_t extension_pos = hex_size_str.find(';');
        if (extension_pos != std::string::npos)
            hex_size_str.resize(extension_pos);
        char *end_ptr = NULL;
        unsigned long parsed_size = std::strtoul(hex_size_str.c_str(), &end_ptr, 16);
        while (end_ptr != NULL && *end_ptr == ' ')
            ++end_ptr;
        if (end_ptr == hex_size_str.c_str() || (end_ptr != NULL && *end_ptr != '\0') ||
            parsed_size > static_cast<unsigned long>(std::numeric_limits<std::size_t>::max()))
        {
            _is_valid = false;
            client.status_code = 400;
            return PARSE_ERROR;
        }
        std::size_t chunk_size = static_cast<std::size_t>(parsed_size);

        client.chunk_parse_position = line_end + 2;

        if (chunk_size == 0)
            return PARSE_COMPLETE;
        if (body_limit > 0 && client.request_body.length() + chunk_size > body_limit)
        {
            _is_valid = false;
            client.status_code = 413;
            return PARSE_ERROR;
        }
        client.pending_chunk_size = chunk_size;
        client.chunk_data_pending = true;
    }
}

Result RequestParser::parseBody(ClientContext &client)
{
    std::size_t headers_end = _raw_request.find("\r\n\r\n");
    if (headers_end == std::string::npos)
        return PARSE_INCOMPLETE;

    std::size_t body_start = headers_end + 4;
    size_t body_limit = requestBodyLimit(client);

    if (client.method == "POST" && !contentTypeAllowed(client))
    {
        _is_valid = false;
        client.status_code = 415;
        return PARSE_ERROR;
    }
        bool has_content_length = client.headers.find("Content-Length") != client.headers.end();
        bool has_transfer_encoding = client.headers.find("Transfer-Encoding") != client.headers.end();
        if (client.method == "POST" && !has_content_length && !has_transfer_encoding &&
            _raw_request.length() > body_start)
        {
            _is_valid = false;
            client.status_code = 411;
            return PARSE_ERROR;
        }

    if (client.headers.find("Transfer-Encoding") != client.headers.end() &&
        client.headers["Transfer-Encoding"] == "chunked")
        return parseChunkedBody(client, body_start);

    if (client.headers.find("Content-Length") != client.headers.end())
    {
        int content_length = std::atoi(client.headers["Content-Length"].c_str());
        if (content_length < 0)
        {
            _is_valid = false;
            client.status_code = 400;
            return PARSE_ERROR;
        }
        if (content_length == 0)
            return PARSE_COMPLETE;

        if (_raw_request.length() - body_start < (std::size_t)content_length)
        {
            return PARSE_INCOMPLETE;
        }
        else if (_raw_request.length() - body_start > (std::size_t)content_length)
        {
            _is_valid = false;
            client.status_code = 400;
            return PARSE_ERROR;
        }
        if (body_limit > 0 && (std::size_t)content_length > body_limit)
        {
            _is_valid = false;
            client.status_code = 413;
            return PARSE_ERROR;
        }

        client.request_body = _raw_request.substr(body_start, content_length);
        return PARSE_COMPLETE;
    }

    return PARSE_COMPLETE;
}

std::vector<std::string> RequestParser::splitLines(const std::string &block) const
{
    std::vector<std::string> lines;
    std::size_t start = 0;
    std::size_t end = block.find("\r\n");

    while (end != std::string::npos)
    {
        lines.push_back(block.substr(start, end - start));
        start = end + 2;
        end = block.find("\r\n", start);
    }

    if (start < block.length())
        lines.push_back(block.substr(start));

    return lines;
}

Result RequestParser::parseHeaders(ClientContext &client)
{
    std::size_t headers_start = _raw_request.find("\r\n");
    if (headers_start == std::string::npos)
        return PARSE_INCOMPLETE;
    headers_start += 2;

    std::size_t headers_end = _raw_request.find("\r\n\r\n", headers_start);
    if (headers_end == std::string::npos)
    {
        if (_raw_request.length() - headers_start > MAX_HEADER_SIZE)
        {
            _is_valid = false;
            client.status_code = 431;
            return PARSE_ERROR;
        }
        return PARSE_INCOMPLETE;
    }

    if (headers_end - headers_start > MAX_HEADER_SIZE)
    {
        _is_valid = false;
        client.status_code = 431;
        return PARSE_ERROR;
    }

    std::string headers_block = _raw_request.substr(headers_start, headers_end - headers_start);
    std::vector<std::string> lines = splitLines(headers_block);
    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        std::string line = lines[i];
        if (line.empty()) continue;

        if (line.length() > MAX_HEADER_SIZE)
        {
            _is_valid = false;
            client.status_code = 431;
            return PARSE_ERROR;
        }

        std::size_t colon = line.find(':');
        if (colon == std::string::npos)
        {
            _is_valid = false;
            client.status_code = 400;
            return PARSE_ERROR;
        }

        std::string key = line.substr(0, colon);
        std::string value = line.substr(colon + 1);

        while (!value.empty() && value[0] == ' ') value.erase(0, 1);

        client.headers[key] = value;
    }
    return PARSE_COMPLETE;
}

std::vector<std::string> RequestParser::splitBySpace(const std::string &line) const
{
    std::vector<std::string> tokens;
    std::size_t start = 0;
    std::size_t end = line.find(' ');

    while (end != std::string::npos)
    {
        if (end > start)
            tokens.push_back(line.substr(start, end - start));
        start = end + 1;
        end = line.find(' ', start);
    }
    if (start < line.length())
        tokens.push_back(line.substr(start));

    return tokens;
}

Result RequestParser::parseFirstLine(ClientContext &client)
{
    std::size_t end_of_first_line = _raw_request.find("\r\n");
    if (end_of_first_line == std::string::npos)
    {
        if (_raw_request.length() > MAX_REQUEST_LINE_LENGTH)
        {
            _is_valid = false;
            client.status_code = 414;
            return PARSE_ERROR;
        }
        return PARSE_INCOMPLETE;
    }
    if (end_of_first_line > MAX_REQUEST_LINE_LENGTH)
    {
        _is_valid = false;
        client.status_code = 414;
        return PARSE_ERROR;
    }

    std::string first_line = _raw_request.substr(0, end_of_first_line);
    std::vector<std::string> tokens = splitBySpace(first_line);

    if (tokens.size() != 3)
    {
        _is_valid = false;
        client.status_code = 400;
        return PARSE_ERROR;
    }

    client.method = tokens[0];
    
    std::size_t qpos = tokens[1].find('?');
    if (qpos != std::string::npos)
    {
        client.path = tokens[1].substr(0, qpos);
        client.query_string = tokens[1].substr(qpos + 1);
    }
    else
    {
        client.path = tokens[1];
        client.query_string = "";
    }
    if (!decodePath(client.path))
    {
        _is_valid = false;
        client.status_code = 400;
        return PARSE_ERROR;
    }
    normalizePath(client.path);

    std::string http_version = tokens[2];

    if (client.method != "GET" && client.method != "POST" && client.method != "DELETE")
    {
        _is_valid = false;
        client.status_code = client.method == "HEAD" ? 405 : 501;
        return PARSE_ERROR;
    }

    if (http_version != "HTTP/1.1" && http_version != "HTTP/1.0")
    {
        _is_valid = false;
        client.status_code = 505;
        return PARSE_ERROR;
    }

    return PARSE_COMPLETE;
}

Result RequestParser::parseRequest(ClientContext &client)
{
    Result result;

    _is_valid = true;

    result = parseFirstLine(client);
    if (result == PARSE_ERROR)
        return result;
    if (result == PARSE_INCOMPLETE)
        return result;

    result = parseHeaders(client);
    if (result == PARSE_ERROR)
        return result;
    if (result == PARSE_INCOMPLETE)
        return result;

    result = parseBody(client);
    if (result == PARSE_ERROR)
        return result;
    if (result == PARSE_INCOMPLETE)
        return result;

    return PARSE_COMPLETE;
}