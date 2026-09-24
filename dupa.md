# 25.07.26
1. każdy plik konfiguracyjny ma mieć blok server - definiują osobne wirtualne serwery - to co bedzie w tym bloku to reguły dla całej przestrzeni, chyba że zostaną niżej nadpisane
	- server_name: nazwa servera, listen: na jakim porcie nasłuchuje (8080), host(IP), client_max_body_size: najwiekszy rozmiar ciała która klient może przesłać na serwer, root: główny folder na dysku z którego serwer bedzie pobierał pliki dla danej ścieżki, error_page_404: tu będzie domyślna strona dla błędu 404 - 404.html
		- location /: strona główna,  default: domyślna strona, allowed_methods: jakie metody są dozwolone, autoindex: funkcja serwera WWW, która odpowiada za automatyczne generowanie strony z listą plików w danym katalogu, jeśli pod żądanym adresem URL nie ma domyślnego pliku indeksowego (takiego jak np. index.html czy index.php)

2. 301 - kod statusu HTTP - moved permanently, 302 - moved temporarly

Parser:
1. funkcja parse:
	- sprawdza czy plik sie w ogóle otwiera

# 26.07.26

	std::string::npos - stała wartość która pokazuje - NIE ZNALEZIONO

	servers.push_back(server); - dodajemy server do listy wektorów serwerów

funkcja parse przesyła informacje do funkcji parseServerBlock i tokenizuje informacje do pól w strukturze ServerConfig
nie ma jeszcze funkcji tokenizującej dla lokalizacji.
dość sprawdzone, main napisany pod testy czy dobrze zapisuje, trzeba pomyśleć nad testami na ewentualne słabe punkty tokenizera 

# 27.07.26

TODO:
[*] zrobić parser dla location
[] zrobić gówniane configi
[*] przetestować ten tokenizer
[] przerobić troche todo na githubie
[*] opisać działanie każdej funkcji 

[*] kod przy return w location
[*] średniki w parseServerBlock

-> client_max_body_size będzie wyrażany tylko w bajtach

serwer szuka w klamerkach serwerowych czy dla danego błędu ma jakąś stronę, w location jest return kod błędu i strona, czyli użytkownik wchodzi pod inny adres a serwer odsyła odpowiedz z nowym kodem i nowym adresem url

	CO WAŻNE: moja struktura gdy nie ma danej wartości nie ma nic, nie ma tam spacji, czy czegoś jest nicość

funkcja parseLocationBlock parsuje informacje do struktury LocationConfig. gdy nie ma jakiejś wartości wpisuje nic. dodałam return code w strukturze Location Config żeby można było przejść do innej strony z odpowiednim błędem. poprawione średniki w parseServerBlock

jutro walidacja informacji w configu

# 31.07.26

[*] kody error ze stron
[*] zrobić gówniane configi
[*] zacząć robić walidację

Czy nie ma dwóch serwerów o dokładnie takim samym host i port? (Nginx rzuca na to błąd, webserv też powinien).

-> sprawdzenie czy plik ma na pewno roszerzenie .conf
-> walidacja zrobiona, sprawdzam rzeczy czy np istnieją, czy porty są wpoprawnym przedziale dozwolonych numerów, czy inne numerki są w dozwolonym przedziale, ale nie sprawdzam czy np taki plik istnieje, tylko czy napewno nie jest pusty. 


# 07.08.26

Skończony jest parsing pliku konfiguracyjnego, zmergowany i zaczynam request parsing
przykładowe raw bity:
std::string raw_buffer = 
    "GET /index.html HTTP/1.1\r\n"
    "Host: localhost:8080\r\n"
    "User-Agent: Mozilla/5.0 (X11; Fedora; Linux x86_64; rv:109.0) Gecko/20100101 Firefox/119.0\r\n"
    "Accept: text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8\r\n"
    "Accept-Language: pl,en-US;q=0.7,en;q=0.3\r\n"
    "Accept-Encoding: gzip, deflate, br\r\n"
    "Connection: keep-alive\r\n"
    "Upgrade-Insecure-Requests: 1\r\n"
    "\r\n";

std::string raw_buffer = 
    "POST /api/login HTTP/1.1\r\n"
    "Host: 127.0.0.1:8080\r\n"
    "User-Agent: curl/8.4.0\r\n"
    "Accept: */*\r\n"
    "Content-Type: application/x-www-form-urlencoded\r\n"
    "Content-Length: 17\r\n"
    "\r\n"
    "user=sorbiii&id=42";

std::string raw_buffer = 
    "DELETE /images/photo.png?force=true HTTP/1.1\r\n"
    "Host: 127.0.0.1:8088\r\n"
    "User-Agent: PostmanRuntime/7.32.3\r\n"
    "Accept: */*\r\n"
    "Cache-Control: no-cache\r\n"
    "Postman-Token: a1b2c3d4-e5f6-7890-abcd-ef1234567890\r\n"
    "Accept-Encoding: gzip, deflate, br\r\n"
    "Connection: keep-alive\r\n"
    "\r\n";

std::string raw_buffer = 
    "POST /upload HTTP/1.1\r\n"
    "Host: localhost:8088\r\n"
    "User-Agent: Mozilla/5.0 (X11; Fedora; Linux x86_64) Firefox/119.0\r\n"
    "Content-Type: multipart/form-data; boundary=----------------boundary12345\r\n"
    "Content-Length: 145\r\n"
    "Connection: close\r\n"
    "\r\n"
    "----------------boundary12345\r\n"
    "Content-Disposition: form-data; name=\"file\"; filename=\"test.txt\"\r\n"
    "Content-Type: text/plain\r\n"
    "\r\n"
    "Hello 42!\r\n"
    "----------------boundary12345--\r\n";

std::string raw_buffer = 
    "GET / HTTP/1.1\r\n"
    "Host: localhost\r\n"
    "\r\n";

std::string raw_buffer = 
    "get /index.html http/1.1\r\n"
    "host: localhost:8088\r\n"
    "connection: keep-alive\r\n"
    "\r\n";

# 08.08.26

musze stworzyć funkcję, która będzi parsować do docelowej klasy ClientContext informacje z rawbuffera. 

bede do konstruktora przyjmować raw_buffer z danego ClientContext i samego ClientContext
raw_request = raw_buffer -> żebym mogła na nim pracować wewnątrz mojej klasy

# 09.08.26


request parser:
is_valid - czy wszystko w requescie, który dostałam jest git
is_valid = false -> error code 400


dlaczego funkcja parsefirstline: ma najwyższy priorytet i decyduje o tym, czy w ogóle ma sens czytanie reszty zapytania.  Zgodnie ze standardem HTTP/1.1, pierwsza linia zawsze musi być na samym początku surowego bufora. Dopiero pod nią znajdują się nagłówki, a pod nimi (jeśli istnieje) body. Architektura parsowania musi odzwierciedlać strukturę protokołu – idziemy od góry do dołu.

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

zrobiłam parseRequest, fajny konstruktor który od razu robi parsing, implementacja pierwszej linii

## c++ src/main.cpp src/http/RequestParser.cpp src/config/Parser.cpp src/config/ValidateConfig.cpp

jutro parseHeaders(client);


# 13.08.26

## nie mogą być takie same adresy ip w serwerach
## trzeba dodać w makefile żeby obj files robiły się w osobnym folderze 

[*] zrobić makefile
[*] zrobić parseHeaders
[] dodać to że nie mogą być takie same adresy ip

header w raw_bitach zaczyna się na początku, a kończy przy podwójnych nowych liniach

parseHeaders robi co ma robić makefile zrobiony ale adresy ip na następny raz

# 16.08.26

nie zrobiłam tych samych adresów ip ale zrobiłam wstępne parsowanie body
wszystko zapisuje w struktórze, trzeba dodac chunkedbody i tą walidację headera czy coś takiego

# 24.08.26

Krótka odpowiedź brzmi: **nie, osoba od socketów nie musi (i wręcz nie może) znać całkowitej długości z góry**. Na tym właśnie polega cała idea mechanizmu `chunked`.

Oto jak w praktyce wygląda podział ról między osobą piszącą pętlę serwera (sockety) a Twoim parserem w architekturze, w której wszystkie operacje wejścia/wyjścia są nieblokujące i oparte na `poll()`.

### 1. Istota Transfer-Encoding: chunked

Głównym powodem, dla którego wymyślono przesyłanie pakietowe, jest sytuacja, w której klient (lub skrypt CGI) w momencie rozpoczynania wysyłania danych sam **nie wie, jak duże one będą**. Dane są generowane w locie i wysyłane w kawałkach, aż do momentu, gdy nadawca stwierdzi, że to już wszystko (wysyłając paczkę o rozmiarze `0`). Skoro nadawca nie zna całkowitej długości, serwer odbierający sockety tym bardziej jej nie zna.

### 2. Co dokładnie robi "osoba od socketów"?

Zgodnie z wymogami projektu, serwer musi działać asynchronicznie, co oznacza, że wywołanie `recv()` po prostu zrzuca z karty sieciowej to, co akurat przyszło. Osoba od socketów robi tylko dwie rzeczy:

* Czeka, aż `poll()` powie: "Hej, na tym sockecie są nowe dane do przeczytania".


* Odpala `recv()` i dokleja te surowe bajty (tak jak lecą) na sam koniec Twojego bufora `client.raw_buffer` (lub podobnego).



Osoba ta nie wnika w strukturę tych danych, nie szuka paczek i nie liczy szesnastkowych rozmiarów. Zrzuca to na Ciebie.

### 3. Jak serwer dowiaduje się, że klient skończył wysyłać?

To jest kluczowy punkt styku między Waszym kodem. W przypadku `Content-Length` osoba od socketów może łatwo sprawdzić, czy odebrała już zadeklarowaną liczbę bajtów. Przy `chunked` musicie przyjąć jedną z dwóch strategii współpracy:

* **Podejście A (Proste sprawdzenie w socketach):** Osoba od socketów po każdym `recv()` sprawdza surowy bufor pod kątem sekwencji kończącej. Jeśli surowy string kończy się na `0\r\n\r\n`, oznacza to koniec transmisji i można przekazać gotowy bufor do Twojego `RequestParser`.
* **Podejście B (Ciągłe odpytywanie parsera):** Osoba od socketów po każdym odebraniu danych wywołuje Twoją funkcję z parsera (np. `isComplete()`), która sprawdza, czy w buforze znajduje się już pełne żądanie (czy jest końcowe `0\r\n\r\n`).

Obie metody są poprawne, ale musicie ustalić to między sobą. Twoim głównym zadaniem, gdy już dostaniesz zielone światło ("wszystko pobrane"), jest "odśmiecenie" tego surowego tekstu z rozmiarów paczek i zapisanie czystych danych do `client.response_body`, by skrypty CGI dostały surowy plik i znak końca pliku (EOF).

Jak wolisz rozwiązać komunikację z modułem socketów – czy Twój parser ma wystawiać funkcję typu `bool isRequestComplete()`, czy wolisz, żeby osoba od I/O podawała Ci bufor dopiero, gdy sama znajdzie znacznik końca?

    std::string raw_test_request = 
        "POST /upload HTTP/1.1\r\n"
        "Host: 127.0.0.1:8080\r\n"
        "Transfer-Encoding: chunked\r\n"
        "\r\n"
        "3\r\n"
        "Cze\r\n"
        "3\r\n"
        "ść \r\n"
        "3\r\n"
        "42!\r\n"
        "0\r\n"
        "\r\n"; -> nie zadziała będzie kod 400 bo polskie znaki

musze wypisać co oznaczają dane kody 