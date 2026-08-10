#include "../includes/config/Parser.hpp"
#include "../includes/ClientContext.hpp"
#include "../includes/http/RequestParser.hpp"

int main(int argc, char **argv)
{
	if (argc != 2)
	{
		std::cerr << "Usage: " << argv[0] << " <config.conf>" << std::endl;
		return 1;
	}
	std::string raw_test_request = "GET /index.html HTTP/1.1\r\nHost: localhost:8080\r\n\r\n";

    int dummy_fd = 1;
    ClientContext client(dummy_fd);

    client.raw_buffer = raw_test_request;
	RequestParser parser(client.raw_buffer, client);
	return 0;
}