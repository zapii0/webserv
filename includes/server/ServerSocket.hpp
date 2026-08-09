#ifndef SERVER_SOCKET_HPP
# define SEVER_SOCKET_HPP

# include <sys/socket.h> // socket() bind() listen() accept() recv() send()
# include <cstring>
# include <netinet/in.h> // sockaddr_in
# include <arpa/inet.h> // inet_ntoa() inet_addr() htons() htonl() ntohs() ntohl()
# include <poll.h>
# include "../ClientContext.hpp"

class ServerSocket
{
private:
	int			_fd;
	int			_port;
	sockaddr_in	_address;
public:
	std::vector<ClientContext> clients;

	ServerSocket(int port);

    void bindSocket();
    void listenSocket();

    void acceptClient();

    int getFd() const { return _fd; }
};

class Poller
{
private:
public:
};

#endif