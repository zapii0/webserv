# include <sys/socket.h> // socket() bind() listen() accept() recv() send()
# include <cstring>
# include <netinet/in.h> // sockaddr_in
# include <arpa/inet.h> // inet_ntoa() inet_addr() htons() htonl() ntohs() ntohl()
# include <poll.h>
# include <iostream>
#include <unistd.h>
// struct pollfd {
// 	int   fd;         /* file descriptor */
// 	short events;     /* requested events */
// 	short revents;    /* returned events */
// };

#define PORT 8080

int main()
{
    int server_fd = socket(AF_INET, SOCK_STREAM, 0); // AF_INET - IPv4 Internet protocols, SOCK_STREAM - TCP, 0 - default protocol (TCP for SOCK_STREAM)
    if (server_fd < 0) {
        std::cerr << "Failed to create socket." << std::endl;
        return (1);
    }

    sockaddr_in addr; // https://stackoverflow.com/questions/21099041/why-do-we-cast-sockaddr-in-to-sockaddr-when-calling-bind
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = INADDR_ANY; // The INADDR_ANY constant allows the server to accept connections on any of the host's IP addresses.
	addr.sin_port = htons(PORT); // The htons() function converts the unsigned short integer hostshort from host byte order to network byte order.

	if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0)
	{
		std::cerr << "Failed to bind socket." << std::endl;
		close(server_fd);
		return (1);
	}
	
	if (listen(server_fd, SOMAXCONN) < 0) // marks the socket as a passive socket, that is, as a socket that will be used to accept incoming connection requests using accept(). SOMAXCONN is a constant that defines the maximum length for the queue of pending connections it's set to the maximum value allowed by the system (you can check in /proc/sys/net/core/somaxconn)
	{
		std::cerr << "Failed to listen on socket." << std::endl;
		close(server_fd);
		return (1);
	}

	// loop

	while (1)
	{
		sockaddr_in	client_addr;
		socklen_t client_addr_len = sizeof(client_addr);
		// accept() blocks and waits until a client connects but we know from poll that the client is ready
		int client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_addr_len); // The accept() function extracts the first connection request on the queue of pending connections for the listening socket, sockfd, creates a new connected socket, and returns a new file descriptor referring to that socket. The newly created socket is not in the listening state. The original socket sockfd is unaffected by this call.
		if (client_fd < 0)
		{
			std::cerr << "Failed to accept connection." << std::endl;
			continue;
		}

		char buffer[1024] = {0};

		int bytes_read = recv(client_fd, buffer, sizeof(buffer), 0); // The recv() function is used to receive messages from a socket. It is typically used with connection-oriented sockets (e.g., TCP) to receive data from a connected peer.
		
		if (bytes_read < 0)
		{
			std::cerr << "Failed to read from socket." << std::endl;
			close(client_fd);
			continue;
		}

		std::cout << "Received: " << buffer << std::endl;

		const char* response = "HTTP/1.1 200 OK\r\nContent-Length: 12\r\n\r\nHello World!";
		send(client_fd, response, strlen(response), 0); // The send() function is used to transmit a message to another socket. It is typically used with connection-oriented sockets (e.g., TCP) to send data to a connected peer.

		close(client_fd);
	}
}