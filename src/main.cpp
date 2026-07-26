#include "../includes/config/Parser.hpp"

int main(int argc, char **argv)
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
		}
	}
	catch (const std::exception &e)
	{
		std::cerr << "Error: " << e.what() << std::endl;
		return 1;
	}
	return 0;
}