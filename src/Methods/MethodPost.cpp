#include "../../includes/Methods.hpp"
#include <sstream>
#include <string>

// int main(void)
// {
//     ClientContext ctx(5);
//     ctx.path = "index.html";
//     ctx.Config.root = "public";
//     ctx.response_body = "test";
//     ctx.Config.error_pages[404] = "error_404.html";
//     ctx.Config.error_pages[403] = "error_403.html";
//     ctx.Config.error_pages[500] = "error_500.html";
    
//     PostMethod(ctx);
//     //debug
//     return 0;
// }

void    PostMethod(ClientContext &ctx) {
    int file_index = ctx.path.find_last_of("/") + 1;
    std::string fileName = ctx.path.substr(file_index);
    std::string upload_dir = ctx.Config.root + "/upload";
    std::string fullPath = RootPathJoin(fileName, upload_dir);

    if (isPathSafe(fullPath))
        CreateAndWrite(fullPath, ctx);
    else
        ctx.status_code = 400;
    if (ctx.status_code == 201)
        ctx.response_body = "<html><body><h1>201 Created</h1><p>File saved successfully.</p></body></html>";
    else
        errorPageGetter(ctx);
    BuildHeaders(ctx, fullPath);
    std::cout << "POST Full Path: " << fullPath << std::endl;
    std::cout << "Status Code: " << ctx.status_code << std::endl;
}

void    CreateAndWrite(std::string &fullPath, ClientContext &ctx) {
    std::string originalPath = fullPath;
    std::string stem = originalPath;
    std::string extension;
    std::size_t slash = originalPath.find_last_of('/');
    std::size_t dot = originalPath.find_last_of('.');
    if (dot != std::string::npos && (slash == std::string::npos || dot > slash))
    {
        stem = originalPath.substr(0, dot);
        extension = originalPath.substr(dot);
    }

    int fd = -1;
    for (unsigned long suffix = 0; suffix <= 2147483647UL; ++suffix)
    {
        if (suffix == 0)
            fullPath = originalPath;
        else
        {
            std::ostringstream candidate;
            candidate << stem << suffix << extension;
            fullPath = candidate.str();
        }

        fd = open(fullPath.c_str(), O_CREAT | O_WRONLY | O_EXCL, 0644);
        if (fd >= 0)
            break;
        if (errno != EEXIST)
            break;
    }

    if (fd == -1)
    {
        if (errno == EACCES)
            ctx.status_code = 403;
        else if (errno == ENOENT)
            ctx.status_code = 404;
        else
            ctx.status_code = 500;
        return;
    }

    std::size_t written = 0;
    while (written < ctx.request_body.size())
    {
        ssize_t bytes_written = write(fd, ctx.request_body.c_str() + written,
            ctx.request_body.size() - written);
        if (bytes_written <= 0)
        {
            close(fd);
            std::remove(fullPath.c_str());
            ctx.status_code = 500;
            return;
        }
        written += static_cast<std::size_t>(bytes_written);
    }
    close(fd);
    ctx.status_code = 201;
}
