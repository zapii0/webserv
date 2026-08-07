#include "includes/ClientContext.hpp"
#include <sstream>

int main(void)
{
    ClientContext ctx(5);
    ctx.path = ""; // to test put here any file from /public eg: "/test.html";. if u want to test deafult put here "" or "/"
    
    GetMethod(ctx);
    //debug
    std::cout << "response header: " << ctx.response_headers << std::endl;
    std::cout << "response body: " << ctx.response_body << std::endl;
    std::cout << "status code: " << ctx.status_code << std::endl;
    return 0;
}

void    GetMethod(ClientContext& ctx) {
    std::string full_path = RootPathJoin(ctx.path, ctx.ServerConfig.root);
    FileCheck(full_path, ctx);
    if (ctx.status_code == 200)
        OpenAndReadingFile(full_path, ctx);
    else
        errorPageGetter(ctx);
    std::string mimeType = MimeTypeSetter(full_path);
    std::cout << "Mimetype: " << mimeType << std::endl;

    std::stringstream ss;
    ss << ctx.response_body.size();
    //http protocol  update
    ctx.response_headers = "HTTP/1.1 200 OK\r\n";
    ctx.response_headers += "Content-Type: " + mimeType + "\r\n";
    ctx.response_headers += "Content-Length: " + ss.str() + "\r\n";
    ctx.response_headers += "\r\n";
    
    std::cout << "Full Path: " << full_path << std::endl;
}

//Function that takes type of file eg:(.html) and convert it to the output given for browser to identify send code
std::string MimeTypeSetter(std::string &full_path) {
    size_t dotIndex = full_path.find_last_of(".");
    if (dotIndex == std::string::npos)
        return ("text/plain"); //deafult
    std::string type = full_path.substr(dotIndex);

    static std::map<std::string, std::string> mime_map;
    if (mime_map.empty())// map of types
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


//Root + Path = full path eg: (/public + /index.html = /public/index.html)
std::string RootPathJoin(std::string path, std::string root) {
    std::string joinedString;

    if (path == "/" || path == "")
    {
        joinedString = root + "/index.html";
        return (joinedString);
    }
    joinedString = "/" + root + "/" + path;
    return (joinedString);
}


//Checker for errors while opening file
void    FileCheck(const std::string fullPath, ClientContext& ctx) {
    struct stat file_info;

    if (stat(fullPath.c_str(), &file_info) == -1)
    {
        int error_code = errno;
        if (error_code == ENOENT)
            ctx.status_code = 404; //No such a file or directory
        else if (error_code == EACCES)
            ctx.status_code = 403; //Premission denied
        else
            ctx.status_code = 500; //Sys erorr
        return ;
    }
    if (!S_ISREG(file_info.st_mode))
    {
        ctx.status_code = 403; //Directory
        return ;
    }
    ctx.status_code = 200; //Correct
}


//Opening and reading file and copying texr to response
void    OpenAndReadingFile(std::string full_path, ClientContext &ctx) {
    int fd = open(full_path.c_str(), O_RDONLY);
    if (fd == -1)
    {
        ctx.status_code = 500; //Sys error, Filee errors checked in FileCheck()
        return ;
    }
    char buffer[4096];
    ssize_t bytes_read;
    while ((bytes_read = read(fd, buffer, sizeof(buffer))) > 0)
    {
        ctx.response_body.append(buffer, bytes_read);
        std::cout << "file: " << buffer << std::endl;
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
    std::map <int, std::string>::iterator it = ctx.ServerConfig.error_pages.find(ctx.status_code);
    if (it != ctx.ServerConfig.error_pages.end())
    {
        full_path = "./" + ctx.ServerConfig.root + "/" + it->second;
        OpenAndReadingFile(full_path, ctx);
    }
    else
    {
        full_path = "./" + ctx.ServerConfig.root + "/defaultErrorPage.html";
        OpenAndReadingFile(full_path, ctx);
    }
}

//to do
//path travelsal