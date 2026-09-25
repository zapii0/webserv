#include "../includes/config/Parser.hpp"
#include "../includes/ClientContext.hpp"
#include "../includes/http/RequestParser.hpp"
#include "../includes/server/ServerSocket.hpp"
#include "../includes/server/Poller.hpp"
#include <string>

bool g_debug = false;

int main(int argc, char **argv)
{
    std::string config_file;

    if (argc == 2)
    {
        config_file = argv[1];
    }
    else if (argc == 3 && std::string(argv[1]) == "-debug")
    {
        g_debug = true;
        config_file = argv[2]; 
    }
    else
    {
        std::cerr << "Usage: " << argv[0] << " [-debug] <config.conf>" << std::endl;
        return 1;
    }

    Parser parser(config_file);
	try
    {
        std::vector<ServerConfig> servers = parser.parse();
        if (g_debug)
        {
            std::cout << "Successfully parsed " << servers.size() << " server(s)!\n" << std::endl;
        }
        Poller  PollManager(servers);
        PollManager.runPollLoop();
    }
    catch(const std::exception& e)
    {
        std::cerr << e.what() << '\n';
        return 1; 
    }
    
    return 0;
}