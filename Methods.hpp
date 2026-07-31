

#ifndef CLIENT_CONTEXT_HPP
#define CLIENT_CONTEXT_HPP

#include "ClientContext.hpp"

class ClientContext;

std::string RootPathJoin(std::string path);
void    FileCheck(const std::string fullPath, ClientContext& ctx);
void    OpenAndReadingFile(std::string full_path, ClientContext &ctx);
void    GetMethod(ClientContext& ctx);
std::string MimeTypeSetter(std::string &full_path);


#endif
