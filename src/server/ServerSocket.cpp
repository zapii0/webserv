#include "../../includes/server/ServerSocket.hpp"

ServerSocket::ServerSocket(int port) : _port(port)
{
	_fd = socket(AF_INET, SOCK_STREAM, 0); // AF_INET - IPv4 Internet protocols, SOCK_STREAM - TCP, 0 - default protocol (TCP for SOCK_STREAM)

	_address.sin_family = AF_INET; // AF_INET - IPv4 Internet protocols
	_address.sin_addr.s_addr = INADDR_ANY; // The INADDR_ANY constant allows the server to accept connections on any of the host's IP addresses.
	_address.sin_port = htons(port); // The htons() function converts the unsigned short integer hostshort from host byte order to network byte order.
}

ServerSocket::~ServerSocket() {}

void ServerSocket::acceptClient()
{
	// address, accept()
	clients.emplace_back(fd);
}
