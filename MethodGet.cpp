#include "ClientContext.hpp"

int main(void)
{
    ClientContext ctx(5);
    ctx.path = "/";
    
    GetMethod(ctx);
    return 0;
}

void    GetMethod(ClientContext& ctx) {
    std::string full_path = RootPathJoin(ctx.path);
    FileCheck(full_path, ctx);
    if (ctx.status_code == 200)
        OpenAndReadingFile(full_path, ctx);
    else
        return ;
    std::cout << ctx.response_body << "\n" << ctx.status_code << "\n" << full_path;
}

//Root + Path = full path etc. (/public + /index.html = /public/index.html)
std::string RootPathJoin(std::string path) {
    std::string joinedString;

    if (path == "/")
    {
        joinedString = DEFAULT_ROOT + "/index.html";
        return (joinedString);
    }
    joinedString = DEFAULT_ROOT + path;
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
        std::cout << buffer;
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
