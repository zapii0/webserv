#include "../../includes/ClientContext.hpp"
#include "../../includes/Methods.hpp"
#include <dirent.h>
#include <sstream>

static bool autoindexEnabled(const ClientContext &ctx)
{
    size_t longest_match = 0;
    bool enabled = false;
    for (size_t i = 0; i < ctx.Config.locations.size(); ++i)
    {
        const std::string &location = ctx.Config.locations[i].path;
        bool matches = ctx.path.find(location) == 0;
        if (matches && location != "/" && location[location.length() - 1] != '/' &&
            ctx.path.length() > location.length() &&
            ctx.path[location.length()] != '/')
            matches = false;
        if (matches && location.length() >= longest_match)
        {
            longest_match = location.length();
            enabled = ctx.Config.locations[i].autoindex;
        }
    }
    return enabled;
}

static std::string htmlEscape(const std::string &value)
{
    std::string escaped;
    for (size_t i = 0; i < value.length(); ++i)
    {
        if (value[i] == '&') escaped += "&amp;";
        else if (value[i] == '<') escaped += "&lt;";
        else if (value[i] == '>') escaped += "&gt;";
        else if (value[i] == '"') escaped += "&quot;";
        else escaped += value[i];
    }
    return escaped;
}

static bool buildDirectoryListing(ClientContext &ctx, const std::string &path)
{
    if (!autoindexEnabled(ctx))
        return false;

    DIR *directory = opendir(path.c_str());
    if (directory == NULL)
        return false;

    std::ostringstream html;
    html << "<!doctype html><html><head><meta charset=\"utf-8\"><title>Index of "
         << htmlEscape(ctx.path) << "</title></head><body><h1>Index of "
         << htmlEscape(ctx.path) << "</h1><ul>";
    struct dirent *entry;
    while ((entry = readdir(directory)) != NULL)
    {
        std::string name = entry->d_name;
        if (name == "." || name == "..")
            continue;
        html << "<li><a href=\"" << htmlEscape(ctx.path)
             << (ctx.path[ctx.path.length() - 1] == '/' ? "" : "/")
             << htmlEscape(name) << "\">" << htmlEscape(name) << "</a></li>";
    }
    closedir(directory);
    html << "</ul></body></html>";

    ctx.response_body = html.str();
    ctx.status_code = 200;
    ctx.is_directory_listing = true;
    return true;
}

void GetMethod(ClientContext& ctx) {
    std::string full_path = ctx.resolved_path.empty() ? ctx.path : ctx.resolved_path;

    if (isPathSafe(full_path))
    {
        struct stat path_info;
        if (stat(full_path.c_str(), &path_info) == 0 && S_ISDIR(path_info.st_mode) &&
            buildDirectoryListing(ctx, full_path))
            BuildHeaders(ctx, full_path);
        else
            FileCheck(full_path, ctx);
    }
    else
        ctx.status_code = 400;

    if (ctx.status_code == 200 && !ctx.is_directory_listing)
        OpenAndReadFile(full_path, ctx);
    else if (ctx.status_code != 200)
        errorPageGetter(ctx);

    BuildHeaders(ctx, full_path);

    if (g_debug)
    {
        std::cout << "GET Full Path: " << full_path << std::endl;
    }
}


void    BuildHeaders(ClientContext& ctx, std::string full_path) {
    std::stringstream len_ss;
    std::stringstream status_ss;
    std::string status_msg;
    std::string mimeType = "text/html";

    len_ss << ctx.response_body.size();
    status_ss << ctx.status_code;

    if (ctx.status_code == 200)
    {
        status_msg = "OK";
        mimeType = ctx.is_directory_listing ? "text/html" : MimeTypeSetter(full_path);
    }
    else if (ctx.status_code == 201)
        status_msg = "Created";
    else if (ctx.status_code == 204)
        status_msg = "No Content";
    else if (ctx.status_code == 301)
        status_msg = "Moved Permanently";
    else if (ctx.status_code == 302)
        status_msg = "Found";
    else if (ctx.status_code == 400)
        status_msg = "Bad Request";
    else if (ctx.status_code == 403)
        status_msg = "Forbidden";
    else if (ctx.status_code == 404)
        status_msg = "Not Found";
    else if (ctx.status_code == 405)
        status_msg = "Method Not Allowed";
    else if (ctx.status_code == 408)
        status_msg = "Request Timeout";
        else if (ctx.status_code == 411)
            status_msg = "Length Required";
    else if (ctx.status_code == 409)
        status_msg = "Conflict";
    else if (ctx.status_code == 413)
        status_msg = "Payload Too Large";
    else if (ctx.status_code == 414)
        status_msg = "URI Too Long";
    else if (ctx.status_code == 415)
        status_msg = "Unsupported Media Type";
    else if (ctx.status_code == 431)
        status_msg = "Request Header Fields Too Large";
    else if (ctx.status_code == 501)
        status_msg = "Not Implemented";
    else if (ctx.status_code == 502)
        status_msg = "Bad Gateway";
    else if (ctx.status_code == 504)
        status_msg = "Gateway Timeout";
    else if (ctx.status_code == 505)
        status_msg = "HTTP Version Not Supported";
    else
        status_msg = "Internal Server Error";

    ctx.response_headers = "HTTP/1.0 " + status_ss.str() + " " + status_msg + "\r\n";
    ctx.response_headers += "Content-Type: " + mimeType + "\r\n";
    ctx.response_headers += "Content-Length: " + len_ss.str() + "\r\n";
    ctx.response_headers += "Connection: close\r\n";
    if (!ctx.redirect_location.empty())
        ctx.response_headers += "Location: " + ctx.redirect_location + "\r\n";
    ctx.response_headers += "\r\n";
}


std::string MimeTypeSetter(std::string &full_path) {
    size_t dotIndex = full_path.find_last_of(".");
    if (dotIndex == std::string::npos)
        return ("text/plain"); 
    std::string type = full_path.substr(dotIndex);

    static std::map<std::string, std::string> mime_map;
    if (mime_map.empty())
    {
        mime_map[".html"] = "text/html";
        mime_map[".htm"] = "text/html";
        mime_map[".css"] = "text/css";
        mime_map[".js"] = "application/javascript";
        mime_map[".json"] = "application/json";
        mime_map[".png"] = "image/png";
        mime_map[".jpg"] = "image/jpeg";
        mime_map[".jpeg"] = "image/jpeg";
        mime_map[".gif"] = "image/gif";
        mime_map[".ico"] = "image/x-icon";
        mime_map[".txt"] = "text/plain";
    }

    std::map<std::string, std::string>::iterator it = mime_map.find(type);
    if (it != mime_map.end())
        return (it->second);
    return ("text/plain");
}


std::string RootPathJoin(std::string path, std::string root) {
    std::string joinedString;
    if (path == "/" || path == "")
    {
        joinedString = "./" + root + "/index.html";
        return (joinedString);
    }
    if (path[0] == '/')
        joinedString = "./" + root + path;
    else
        joinedString = "./" + root + "/" + path;
    return (joinedString);
}


void    FileCheck(const std::string fullPath, ClientContext& ctx) {
    struct stat file_info;
    if (stat(fullPath.c_str(), &file_info) == -1)
    {
        int error_code = errno;
        if (error_code == ENOENT)
            ctx.status_code = 404; 
        else if (error_code == EACCES)
            ctx.status_code = 403; 
        else
            ctx.status_code = 500; 
        return ;
    }
    if (!S_ISREG(file_info.st_mode))
    {
        ctx.status_code = 403; 
        return ;
    }
    ctx.status_code = 200; 
}


void    OpenAndReadFile(std::string full_path, ClientContext &ctx) {
    int fd = open(full_path.c_str(), O_RDONLY);
    if (fd == -1)
    {
        ctx.status_code = 500; 
        return ;
    }

    char buffer[4096];
    ssize_t bytes_read;
    while ((bytes_read = read(fd, buffer, sizeof(buffer))) > 0)
    {
        ctx.response_body.append(buffer, bytes_read);
        // if (g_debug)
        // {
        //     std::cout << "file: ";
        //     std::cout.write(buffer, bytes_read);
        //     std::cout << std::endl;
        // }
    }
    close(fd);

    if (bytes_read == -1)
    {
        ctx.status_code = 500;
        ctx.response_body.clear();
        return ;
    }
    ctx.status_code = 200;
}


void    errorPageGetter(ClientContext &ctx) {
    std::string full_path;
    int original_status = ctx.status_code;

    std::map <int, std::string>::iterator it = ctx.Config.error_pages.find(ctx.status_code);

    if (it != ctx.Config.error_pages.end())
    {
        full_path = "./" + ctx.Config.root + "/" + it->second;
        OpenAndReadFile(full_path, ctx);
        ctx.status_code = original_status;
    }
    else
    {
        full_path = "./" + ctx.Config.root + "/defaultErrorPage.html";
        OpenAndReadFile(full_path, ctx);
        ctx.status_code = original_status;
    }
}


bool    isPathSafe(std::string full_path) {
    if (full_path.find("../") != std::string::npos ||
        (full_path.length() >= 2 &&
         full_path.compare(full_path.length() - 2, 2, "..") == 0))
        return (false);
    return (true);
}