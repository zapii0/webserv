#include "../../includes/http/RequestParser.hpp"

RequestParser::RequestParser(const std::string &request, ClientContext &client) : _raw_request(request), _is_valid(true)
{
	parseRequest(client);
}

RequestParser::~RequestParser() {}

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

	std::cout << "[DEBUG splitBySpace] Znalezione tokeny (" << tokens.size() << "): ";
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        std::cout << "[" << tokens[i] << "] ";
    }
    std::cout << std::endl;

	return tokens;
}

void RequestParser::parseFirstLine(ClientContext &client)
{
	std::size_t end_of_first_line = _raw_request.find("\r\n");
	if (end_of_first_line == std::string::npos)
	{
		_is_valid = false;
		client.status_code = 400;
		return;
	}
	std::string first_line = _raw_request.substr(0, end_of_first_line);
	std::vector<std::string> tokens = splitBySpace(first_line);

	if (tokens.size() != 3) {
        _is_valid = false;
        client.status_code = 400;
        return;
    }

    client.method = tokens[0];
    client.path = tokens[1];
}

void RequestParser::parseRequest(ClientContext &client)
{
	parseFirstLine(client);
	if (!_is_valid)
		return;
}