

#ifndef METHODS_HPP
#define METHODS_HPP

#include "ClientContext.hpp"

class ClientContext;

void    BuildHeaders(ClientContext& ctx, std::string full_path);
bool    isPathSafe(std::string full_path);
void    errorPageGetter(ClientContext &ctx);
std::string RootPathJoin(std::string path, std::string root);
void    FileCheck(const std::string fullPath, ClientContext& ctx);
void    OpenAndReadingFile(std::string full_path, ClientContext &ctx);
std::string MimeTypeSetter(std::string &full_path);
void    GetMethod(ClientContext& ctx);


#endif
