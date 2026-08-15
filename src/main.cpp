#include "../includes/config/Parser.hpp"
#include "../includes/server/ServerSocket.hpp"
#include "../includes/server/Poller.hpp"

int	printParsed(char **argv)
{
	try
	{
		Parser parser(argv[1]);

		std::vector<ServerConfig> servers = parser.parse();

		std::cout << "Successfully parsed " << servers.size() << " server(s)!\n"
				  << std::endl;

		for (size_t i = 0; i < servers.size(); ++i)
		{
			std::cout << "Server #" << (i + 1) << ":" << std::endl;
			std::cout << "  Name: " << servers[i].server_name << std::endl;
			std::cout << "  Port: " << servers[i].port << std::endl;
			std::cout << "  Host: " << servers[i].host << std::endl;
			std::cout << "  client_max: " << servers[i].client_max_body_size << std::endl;
			std::cout << "  Root: " << servers[i].root << std::endl;
			std::cout << "  Error Pages:" << std::endl;
			if (servers[i].error_pages.empty())
			{
				std::cout << "    (none)" << std::endl;
			}
			else
			{
				std::map<int, std::string>::const_iterator it;
				for (it = servers[i].error_pages.begin(); it != servers[i].error_pages.end(); ++it)
				{
					std::cout << "  Code " << it->first << " -> " << it->second << std::endl;
				}
			}
			std::cout << "  Locations count: " << servers[i].locations.size() << std::endl;
			std::cout << "-----------------------------------" << std::endl;
			
			std::cout << "  Locations (" << servers[i].locations.size() << "):" << std::endl;
				for (size_t j = 0; j < servers[i].locations.size(); ++j) {
					const LocationConfig& loc = servers[i].locations[j];
					std::cout << "    --- Location [" << loc.path << "]" << std::endl;
					std::cout << "        Default file: " << loc.default_file << std::endl;
					std::cout << "        Autoindex: " << (loc.autoindex ? "on" : "off") << std::endl;
					std::cout << "        Return code: " << loc.return_code << std::endl;
					std::cout << "        Return URL: " << loc.return_url << std::endl;
					std::cout << "        CGI: ext=" << loc.cgi_ext << ", path=" << loc.cgi_path << std::endl;
					
					std::cout << "        Allowed methods: ";
					for (size_t k = 0; k < loc.allowed_methods.size(); ++k) {
						std::cout << loc.allowed_methods[k] << " ";
					}
					std::cout << std::endl;
				}
		}
	}
	catch (const std::exception &e)
	{
		std::cerr << "Error: " << e.what() << std::endl;
		return 1;
	}
	return (0);
}

int main(int argc, char **argv)
{
	if (argc != 2)
	{
		std::cerr << "Usage: " << argv[0] << " <config.conf>" << std::endl;
		return 1;
	}
	// printParsed(argv);
	Parser parser(argv[1]);

	std::vector<ServerConfig> servers = parser.parse();

	std::cout << "Successfully parsed " << servers.size() << " server(s)!\n"
				<< std::endl;
				
	Poller	PollManager(servers);
	PollManager.runPollLoop();
	// while (running == true)
	// {
	// 	poll(_pollfds.data(), _pollfds.size(), -1);

	// 	for (each ready fd)
	// 	{
	// 		if (fd == listening socket)
	// 		{
	// 			acceptClient();
	// 		}
	// 		else if (fd has POLLIN)
	// 		{
	// 			receiveData();
	// 		}
	// 		else if (fd has POLLOUT)
	// 		{
	// 			sendData();
	// 		}
	// 	}
	// }
	
	return 0;
}