#include "../../includes/server/Poller.hpp"

Poller::Poller(std::vector<ServerConfig> servers)
{
	for (size_t i = 0; i < servers.size(); ++i)
	{
		_sockets.emplace_back(servers[i].port);
		std::cout << "Socket " << (i + 1) << ":	fd:	" << _sockets[i].getFd() << "	port:	"<< _sockets[i].getPort() << std::endl;
		addPollFd(_sockets[i].getFd(), POLLIN);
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

            int fd = _pollfds[i].fd;

            if (isListeningSocket(fd))
                handleListeningSocket(fd);
            else
                handleClientSocket(fd);
        }
		// add / remove fds in poll struct
	}
}
