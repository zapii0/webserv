#include "../../includes/server/Poller.hpp"

Poller::Poller(std::vector<ServerConfig> servers)
{
	for (size_t i = 0; i < servers.size(); ++i)
	{
		_sockets.emplace_back(servers[i].port);
		_sockets[i].bind_n_listenSocket();
		std::cout << "Socket " << (i + 1) << ":	fd:	" << _sockets[i].getFd() << "	port:	"<< _sockets[i].getPort() << std::endl;
		addPollFd(_sockets[i].getFd(), POLLIN);
	}

	for (size_t i = 0; i < _pollfds.size(); ++i)
	{
		std::cout << _pollfds[i].fd <<_pollfds[i].events << _pollfds[i].revents << std::endl;
	}
}

Poller::~Poller() {}

bool Poller::isListeningSocket(int fd) const
{
	for (size_t i = 0; i < _sockets.size(); i++)
	{
		if (fd == _sockets[i].getFd())
			return (true);
	}
	return (false);
}

void Poller::addPollFd(int fd, short events)
{
	struct pollfd pfd;

	pfd.fd = fd;
	pfd.events = events;
	pfd.revents = 0;

	_pollfds.push_back(pfd);
}

void	Poller::handleListeningSocket(int fd)
{
	std::cout << "server	" << fd << std::endl;
	// sockaddr_in client_addr{};
	// socklen_t client_addr_len = sizeof(client_addr);
	// // accept() blocks and waits until a client connects
	// int client_fd = accept(fd, (struct sockaddr*)&client_addr, &client_addr_len); // The accept() function extracts the first connection request on the queue of pending connections for the listening socket, sockfd, creates a new connected socket, and returns a new file descriptor referring to that socket. The newly created socket is not in the listening state. The original socket sockfd is unaffected by this call.
	// if (client_fd < 0)
	// {
	// 	std::cerr << "Failed to accept connection." << std::endl;
	// }
	// // add clients
	// ClientContext client(fd);
	// -------
	int clientFd = accept(fd, NULL, NULL);
	if (clientFd < 0)
	{
		std::cerr << "Failed to accept connection." << std::endl;
		return;
	}

    // configure clientFd as non-blocking

    _clients.insert(
        std::make_pair(clientFd, ClientContext(clientFd))
    );

	addPollFd(clientFd, POLLIN);
}
void	Poller::recvFromClient(int fd)
{
	std::cout << "client \n";
	
	char buffer[1024] = {0};

	int bytes_read = recv(fd, buffer, sizeof(buffer), 0); // The recv() function is used to receive messages from a socket. It is typically used with connection-oriented sockets (e.g., TCP) to receive data from a connected peer.
	
	if (bytes_read < 0)
	{
		std::cerr << "Failed to read from socket." << std::endl;
		close(fd);
		return ;
	}

	std::cout << "Received: " << buffer << std::endl;

	// create a response

	for (size_t i = 0; i < _pollfds.size(); ++i)
	{
		if (_pollfds[i].fd == fd)
		{
			_pollfds[i].events = POLLOUT; // or POLLIN | POLLOUT depending on the connection policy - read http1.0 rfcs
			return ;
		}
	}
}

void	Poller::sendToClient(int fd)
{
	const char* response = "HTTP/1.1 200 OK\r\nContent-Length: 12\r\n\r\nHello World!";
	send(fd, response, strlen(response), 0); // The send() function is used to transmit a message to another socket. It is typically used with connection-oriented sockets (e.g., TCP) to send data to a connected peer.

	// close(fd); // not shure if i should close a connection everytime
}

void	Poller::runPollLoop()
{
	while (_is_running)
	{
		int result = poll(&_pollfds[0], _pollfds.size(), -1); // -1 means infinite blocking - no timeout
		if (result < 0)
        {
            // handle error
			throw std::runtime_error("poll error"); // idk if exception here is ok
            continue;
        }
		for (size_t i = 0; i < _pollfds.size(); ++i)
        {
            if (_pollfds[i].revents == 0)
                continue;
			else if ((_pollfds[i].revents & POLLIN) || (_pollfds[i].revents & POLLOUT)) //bitmasks
			{
				int fd = _pollfds[i].fd;

				if (isListeningSocket(fd))
					handleListeningSocket(fd);
				else if (_pollfds[i].revents & POLLIN)
					recvFromClient(fd);
				else
					sendToClient(fd);
			}
        }
		// add / remove fds in poll struct based on a clients container
		// addPollFd(clientFd, POLLIN);
	}
}
