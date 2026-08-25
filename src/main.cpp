#include <iostream>
#include <string>
#include <vector>
#include "../includes/config/Parser.hpp"
#include "../includes/ClientContext.hpp"
#include "../includes/http/RequestParser.hpp"

int main(int argc, char **argv)
{
	std::string config_file = "config/default.conf";
	if (argc == 2)
	{
		config_file = argv[1];
	}
	else if (argc > 2)
	{
		std::cerr << "Usage: " << argv[0] << " [config_file.conf]" << std::endl;
		return 1;
	}

	try
	{
		// 1. Parsowanie pliku konfiguracyjnego
		std::cout << "--- PARSOWANIE KONFIGURACJI ---" << std::endl;
		Parser config_parser(config_file);
		std::vector<ServerConfig> servers = config_parser.parse();

		if (servers.empty())
		{
			std::cerr << "Błąd: Brak skonfigurowanych serwerów!" << std::endl;
			return 1;
		}

		std::cout << "[SUKCES] Wczytano serwerów: " << servers.size() << std::endl;
		std::cout << "Limit body z configu: " << servers[0].client_max_body_size << "\n" << std::endl;

		// 2. Tworzenie klienta i podpięcie konfiguracji
		int dummy_fd = 1;
		ClientContext client(dummy_fd);
		
		// PRZEKAZANIE KONFIGURACJI: Tutaj serwer (np. po accept()) przypisuje klientowi właściwy config!
		client.Config = servers[0]; 

		// 3. Symulacja żądania HTTP (Chunked)
		std::string raw_test_request = 
			"POST /upload HTTP/1.1\r\n"
			"Host: 127.0.0.1:8080\r\n"
			"Transfer-Encoding: chunked\r\n"
			"\r\n"
			"3\r\n"
			"Hel\r\n"
			"3\r\n"
			"lo \r\n"
			"3\r\n"
			"42!\r\n"
			"0\r\n"
			"\r\n";

		client.raw_buffer = raw_test_request;

		std::cout << "--- PRZED PARSOWANIEM ŻĄDANIA ---" << std::endl;
		std::cout << "Początkowe Body: [" << client.request_body << "]" << std::endl;

		// 4. Odpalenie parsera żądania
		RequestParser request_parser(client.raw_buffer, client);

		std::cout << "\n--- PO PARSOWANIU ŻĄDANIA ---" << std::endl;
		std::cout << "Metoda: [" << client.method << "]" << std::endl;
		std::cout << "Status code: " << client.status_code << std::endl;
		std::cout << "Złożone Body: [" << client.request_body << "]" << std::endl;
	}
	catch (const std::exception &e)
	{
		std::cerr << "\n[CRITICAL ERROR] Wyjątek: " << e.what() << std::endl;
		return 1;
	}

	return 0;
}