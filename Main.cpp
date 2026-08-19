#include "includes/ClientContext.hpp"
#include "includes/Methods.hpp"
#include <sstream>
#include <iostream>

// Helper function to reset context and run test
void    ResetAndRunTest(std::string test_name, std::string path, int expected_status, ClientContext& ctx) {
    std::cout << "========================================" << std::endl;
    std::cout << "[TEST] " << test_name << std::endl;
    std::cout << "Path requested: " << path << std::endl;

    // Resetowanie kontekstu klienta dla czystego startu
    ctx.path = path;
    ctx.status_code = 0;
    ctx.response_body.clear();
    ctx.response_headers.clear();

    // Uruchomienie Twojej głównej metody
    GetMethod(ctx);

    // Sprawdzanie wyniku
    if (ctx.status_code == expected_status)
    {
        std::cout << "[SUCCESS] Status code matches: " << ctx.status_code << std::endl;
    }
    else
    {
        std::cout << "[FAILED] Expected " << expected_status << " but got " << ctx.status_code << std::endl;
    }
    
    // Wypisanie wygenerowanych nagłówków do weryfikacji
    std::cout << "\n--- Headers Generated --- \n" << ctx.response_headers;
    std::cout << "========================================\n\n";
}

int main(void)
{
    // Inicjalizacja pustego kontekstu i konfiguracji (symulacja wczytania z .conf)
    ClientContext ctx(5);
    ctx.Config.root = "public";
    ctx.Config.error_pages[404] = "error_404.html";
    ctx.Config.error_pages[403] = "error_403.html";
    ctx.Config.error_pages[500] = "error_500.html";

    std::cout << "Starting WebServ GET Method Tests...\n\n";

    // TEST 1: Prawidłowy plik (Happy Path)
    // Oczekiwany wynik: 200 OK
    ResetAndRunTest("Valid File Request", "/test.html", 200, ctx);

    // TEST 2: Brak podanego pliku (Domyślny Index)
    // Oczekiwany wynik: 200 OK (powinno wczytać /index.html)
    ResetAndRunTest("Root Directory (Index) Request", "/", 200, ctx);

    // TEST 3: Plik nie istnieje
    // Oczekiwany wynik: 404 Not Found (powinno wczytać error_404.html)
    ResetAndRunTest("Non-existent File", "/nie_ma_takiego_pliku.html", 404, ctx);

    // TEST 4: Atak Path Traversal (Wyjście poza root)
    // Oczekiwany wynik: 400 Bad Request
    ResetAndRunTest("Path Traversal Attack 1", "/../../../etc/passwd", 400, ctx);

    // TEST 5: Atak Path Traversal (Podwójne ukośniki)
    // Oczekiwany wynik: 400 Bad Request
    ResetAndRunTest("Path Traversal Attack 2", "//test.html", 400, ctx);

    // TEST 6: Żądanie katalogu bez wskazania pliku (jeśli nie jest to /)
    // Twoja funkcja FileCheck traktuje foldery (!S_ISREG) jako 403.
    // Oczekiwany wynik: 403 Forbidden
    ResetAndRunTest("Directory Request (No File)", "/tajny_katalog", 403, ctx);

    // TEST 7: Awaryjny fallback braku strony błędu
    // Oczekiwany wynik: 501 Not Implemented (i wygenerowany HTML z palca)
    // Celowo używamy statusu 501, którego nie ma w mapie error_pages
    ctx.status_code = 501; 
    std::cout << "========================================" << std::endl;
    std::cout << "[TEST] Fallback HTML Generation (No Custom Error Page)" << std::endl;
    errorPageGetter(ctx);
    if (!ctx.response_body.empty() && ctx.status_code == 501)
        std::cout << "[SUCCESS] Generated emergency HTML for status 501" << std::endl;
    else
        std::cout << "[FAILED] Fallback HTML failed" << std::endl;
    std::cout << "Body:\n" << ctx.response_body << "\n";
    std::cout << "========================================\n\n";

    return 0;
}