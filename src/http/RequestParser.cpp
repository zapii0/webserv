#include "../../includes/http/RequestParser.hpp"

RequestParser::RequestParser(const std::string &request) : _raw_request(request), _is_valid(true)
{
	// parseRequest(client);
}

RequestParser::~RequestParser() {}

Result RequestParser::parseBody(ClientContext &client)
{
	std::size_t headers_end = _raw_request.find("\r\n\r\n");
    if (headers_end == std::string::npos)
    {
        _is_valid = false;
        client.status_code = 400;
        return INCOMPLETE;
    }

	if (client.headers.find("Content-Length") == client.headers.end()) // rfc http 1.0 says "Field names are case-insensitive"
		return COMPLETE;
	int content_length = std::atoi(client.headers["Content-Length"].c_str());
    if (content_length < 0)
    {
        _is_valid = false;
        client.status_code = 400;
        return ERROR;
    }
	if (content_length == 0)
        return COMPLETE;

	std::size_t body_start = headers_end + 4;
	if (_raw_request.length() - body_start < (std::size_t)content_length) // a jak jest większe to git?
    {
        _is_valid = false;
        client.status_code = 400;
        return INCOMPLETE;
    }
	else if (_raw_request.length() - body_start > (std::size_t)content_length)
	{
		_is_valid = false;
        client.status_code = 400;
        return ERROR;
	}

    client.response_body = _raw_request.substr(body_start, content_length);

	return COMPLETE;
}

std::vector<std::string> RequestParser::splitLines(const std::string &block) const
{
	std::vector<std::string> lines;
	std::size_t start = 0;
	std::size_t end = block.find("\r\n");

	while (end != std::string::npos)
	{
		lines.push_back(block.substr(start, end - start));
		start = end + 2; // +2 bo "\r\n" ma dwa znaki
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
	{
		_is_valid = false;
		client.status_code = 400;
		return INCOMPLETE; // czy to wgl jest w stanie tu wejść, skoro już returnuje, jak nie znajdzie tego w parseFirstLine()?
	}
	headers_start += 2; // tu już zaczyna się druga linia Host...

	std::size_t headers_end = _raw_request.find("\r\n\r\n", headers_start);
	std::string headers_block;
	if (headers_end == std::string::npos)
		headers_block = _raw_request.substr(headers_start); // może tak być? czy zawsze musi być \r\n\r\n na końcu?
	else
		headers_block = _raw_request.substr(headers_start, headers_end - headers_start);

	std::vector<std::string> lines = splitLines(headers_block); // nagłówki na pojedyncze linie
	for (std::size_t i = 0; i < lines.size(); ++i)
	{
		std::string line = lines[i];
		if (line.empty())
			continue;

		std::size_t colon = line.find(':');
		if (colon == std::string::npos)
		{
			_is_valid = false;
			client.status_code = 400;
			return ERROR;
		}
		std::string key = line.substr(0, colon);
		std::string value = line.substr(colon + 1);
		while (!value.empty() && value[0] == ' ')
			value.erase(0, 1);
		client.headers[key] = value;
	}
	return INCOMPLETE;
}

std::vector<std::string> RequestParser::splitBySpace(const std::string &line) const
{
	std::vector<std::string> tokens;
	std::size_t start = 0;
	std::size_t end = line.find(' ');

	while (end != std::string::npos)
	{
		if (end > start)
		{
			tokens.push_back(line.substr(start, end - start));
		}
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
		_is_valid = false;
		client.status_code = 400;
		return INCOMPLETE;
	}
	std::string first_line = _raw_request.substr(0, end_of_first_line);
	std::vector<std::string> tokens = splitBySpace(first_line);

	if (tokens.size() != 3)
	{
		_is_valid = false;
		client.status_code = 400;
		return ERROR;
	}

	client.method = tokens[0];
	client.path = tokens[1];

	return INCOMPLETE;
}

Result RequestParser::parseRequest(ClientContext &client)
{
	Result result;
	result = parseFirstLine(client);
	if (!_is_valid)
		return result;

	result = parseHeaders(client);
	if (!_is_valid)
		return result;

	result = parseBody(client);
	if (!_is_valid)
		return result;

	return COMPLETE;
}