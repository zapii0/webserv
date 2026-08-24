#include "../includes/config/Parser.hpp"
#include "../includes/ClientContext.hpp"
#include "../includes/http/RequestParser.hpp"
#include "../includes/server/ServerSocket.hpp"
#include "../includes/server/Poller.hpp"


// int main(int argc, char **argv)
// {
// 	if (argc != 2)
// 	{
// 		std::cerr << "Usage: " << argv[0] << " <config.conf>" << std::endl;
// 		return 1;
// 	}
//     std::string raw_test_request = 
//         "POST /api/login HTTP/1.1\r\n"
//         "Host: 127.0.0.1:8080\r\n"
//         "User-Agent: curl/8.4.0\r\n"
//         "Accept: */*\r\n"
//         "Content-Type: application/x-www-form-urlencoded\r\n"
//         "Content-Length: 17\r\n"
//         "\r\n"
//         "user=sorbiii&id=42";

//     int dummy_fd = 1;
//     ClientContext client(dummy_fd);
//     client.raw_buffer = raw_test_request;

//     std::cout << "--- PRZED PARSOWANIEM ---" << std::endl;
//     std::cout << "Metoda: [" << client.method << "]" << std::endl;
//     std::cout << "Ścieżka: [" << client.path << "]" << std::endl;
//     std::cout << "Liczba nagłówków: " << client.headers.size() << std::endl;
//     std::cout << "Body: [" << client.response_body << "]" << std::endl;
//     std::cout << "Status code: " << client.status_code << std::endl;

//     // Odpalamy parser (wywoła najpierw pierwszą linię, nagłówki i body)
//     RequestParser parser(client.raw_buffer);
// 	Result result = parser.parseRequest(client);

//     std::cout << "\n--- PO PARSOWANIU ---" << std::endl;
// 	std::cout << result << std::endl;
//     std::cout << "Metoda: [" << client.method << "]" << std::endl;
//     std::cout << "Ścieżka: [" << client.path << "]" << std::endl;
//     std::cout << "Status code: " << client.status_code << std::endl;
    
//     // --- DEBUG BODY ---
//     std::cout << "Body: [" << client.response_body << "]" << std::endl;
//     // ------------------

//     // Wypisujemy sparsowane nagłówki z mapy client.headers
//     std::cout << "\n--- SPARSOWANE NAGŁÓWKI (`client.headers`) ---" << std::endl;
//     for (std::map<std::string, std::string>::const_iterator it = client.headers.begin(); it != client.headers.end(); ++it) {
//         std::cout << "Klucz: [" << it->first << "] | Wartość: [" << it->second << "]" << std::endl;
//     }

//     // if (parser.is_Valid()) {
//     //     std::cout << "\n[SUKCES] Request jest poprawny!" << std::endl;
//     // } else {
//     //     std::cout << "\n[BŁĄD] Request niepoprawny! Kod błędu: " << client.status_code << std::endl;
//     // }
    
//     return 0;
// }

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
	return 0;
}