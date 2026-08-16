#include "../includes/config/Parser.hpp"
#include "../includes/ClientContext.hpp"
#include "../includes/http/RequestParser.hpp"

int main(int argc, char **argv)
{
	if (argc != 2)
	{
		std::cerr << "Usage: " << argv[0] << " <config.conf>" << std::endl;
		return 1;
	}
    std::string raw_test_request = 
        "POST /api/login HTTP/1.1\r\n"
        "Host: 127.0.0.1:8080\r\n"
        "User-Agent: curl/8.4.0\r\n"
        "Accept: */*\r\n"
        "Content-Type: application/x-www-form-urlencoded\r\n"
        "Content-Length: 17\r\n"
        "\r\n"
        "user=sorbiii&id=42";

    int dummy_fd = 1;
    ClientContext client(dummy_fd);
    client.raw_buffer = raw_test_request;

    std::cout << "--- PRZED PARSOWANIEM ---" << std::endl;
    std::cout << "Metoda: [" << client.method << "]" << std::endl;
    std::cout << "Ścieżka: [" << client.path << "]" << std::endl;
    std::cout << "Liczba nagłówków: " << client.headers.size() << std::endl;
    std::cout << "Body: [" << client.response_body << "]" << std::endl;
    std::cout << "Status code: " << client.status_code << std::endl;

    // Odpalamy parser (wywoła najpierw pierwszą linię, nagłówki i body)
    RequestParser parser(client.raw_buffer, client);

    std::cout << "\n--- PO PARSOWANIU ---" << std::endl;
    std::cout << "Metoda: [" << client.method << "]" << std::endl;
    std::cout << "Ścieżka: [" << client.path << "]" << std::endl;
    std::cout << "Status code: " << client.status_code << std::endl;
    
    // --- DEBUG BODY ---
    std::cout << "Body: [" << client.response_body << "]" << std::endl;
    // ------------------

    // Wypisujemy sparsowane nagłówki z mapy client.headers
    std::cout << "\n--- SPARSOWANE NAGŁÓWKI (`client.headers`) ---" << std::endl;
    for (std::map<std::string, std::string>::const_iterator it = client.headers.begin(); it != client.headers.end(); ++it) {
        std::cout << "Klucz: [" << it->first << "] | Wartość: [" << it->second << "]" << std::endl;
    }

    // if (parser.is_Valid()) {
    //     std::cout << "\n[SUKCES] Request jest poprawny!" << std::endl;
    // } else {
    //     std::cout << "\n[BŁĄD] Request niepoprawny! Kod błędu: " << client.status_code << std::endl;
    // }
    
    return 0;
}