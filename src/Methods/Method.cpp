#include "../../includes/Methods.hpp"
#include <algorithm>
#include <iostream>

void ExecMethods(ClientContext &ctx) {
    bool method_allowed = true;
    std::cout << "dupa" << std::endl;
    size_t longest_match = 0;
    std::vector<std::string> current_allowed;

    for (size_t i = 0; i < ctx.Config.locations.size(); ++i) {
        if (ctx.path.find(ctx.Config.locations[i].path) == 0) {
            if (ctx.Config.locations[i].path.length() > longest_match) {
                longest_match = ctx.Config.locations[i].path.length();
                current_allowed = ctx.Config.locations[i].allowed_methods;
            }
        }
    }
    if (!current_allowed.empty()) {
        if (std::find(current_allowed.begin(), current_allowed.end(), ctx.method) == current_allowed.end()) {
            method_allowed = false;
        }
    }
    if (!method_allowed) {
        std::cout << "[DEBUG] Odrzucono " << ctx.method << " na ścieżce " << ctx.path << " (Błąd 405)\n";
        ctx.status_code = 405;
        
        errorPageGetter(ctx);
        BuildHeaders(ctx, ctx.path);
        return; // Przerywamy dalsze wykonywanie
    }
    std::string script_path, interpreter;
    if (isCgiRequest(ctx, script_path, interpreter)) {
        ExecCgi(ctx, script_path, interpreter);
        return;
    }
    std::cout << "[DEBUG] Odrzucono " << ctx.method << " na ścieżce " << ctx.path << " (Błąd 405)\n";
    if (ctx.method == "GET") {
        GetMethod(ctx);
    } else if (ctx.method == "POST") {
        PostMethod(ctx);
    } else if (ctx.method == "DELETE") {
        DeleteMethod(ctx);
    } else {
        std::cout << "[DEBUG] Nieznana metoda: " << ctx.method << " (Błąd 501)\n";
        ctx.status_code = 501;
        errorPageGetter(ctx);
        BuildHeaders(ctx, ctx.path);
    }
}