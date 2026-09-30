*This project has been created as part of the 42 curriculum by nadamczy, mzapora, zwloskow*
# Webserv

## Description
**Webserv** is a custom HTTP/1.0 server written from scratch in C++98, without
using any external or Boost libraries. It implements the core mechanics of a
production web server such as NGINX: parsing an NGINX-inspired configuration file,
serving static websites, handling file uploads, running CGI scripts, and returning
accurate HTTP status codes and default error pages — all while remaining single
poll()-driven and fully non-blocking.
 
The goal of the project was to understand how HTTP actually works behind the scenes:
how a browser's request is parsed byte by byte, how a server multiplexes many
clients on one thread, and how a protocol most of us take for granted keeps the
web running.
 
Since this project scope is **HTTP/1.0**, the server processes one request per
connection and does **not** implement keep-alive: every response closes the
connection.
 
## Features
- Non-blocking I/O driven by a single `poll()` call covering every listening
  socket and every client connection (reads and writes alike).
- Multiple `server` blocks, each able to listen on its own `host:port` pair, so
  one instance of the program can serve several websites.
- Per-location configuration: allowed HTTP methods, document root, default
  (index) file, directory listing (autoindex) on/off, HTTP redirections, and
  CGI mapping by file extension.
- `GET`, `POST`, and `DELETE` methods.
- Static file serving, directory listing, and file uploads.
- CGI execution (tested with Python) with the correct environment variables and
  working directory, including support for chunked request bodies.
- Configurable maximum client body size (`client_max_body_size`).
- Default error pages, with the option to override them per server.
- HTTP/1.0 semantics — no keep-alive, one request per connection.

## Instructions
### Compilation
```bash
make        # builds the "webserv" binary
make clean  # removes object files
make fclean # removes object files and the binary
make re     # fclean + all
```
 
The project compiles with `c++` under the flags `-Wall -Wextra -Werror -std=c++98`,
using only the functions allowed by the subject (`socket`, `bind`, `listen`,
`accept`, `poll`, `fork`, `execve`, `pipe`, etc.) — no external or Boost libraries.
 
### Running

```bash
./webserv [path/to/config_file]
```

A default configuration file is provided at `default.conf`. If no configuration
file is given as an argument, this default is used.
 
```bash
./webserv default.conf
```
 
Once running, the server can be tested with any standard web browser, or with
`curl`/`telnet` for raw HTTP requests:
 
```bash
curl -v http://localhost:8080/
telnet localhost 8080
```
 
### Configuration file
 
The configuration syntax is inspired by NGINX's `server` block. Each `server {}`
block defines one listening `host:port` pair, and can contain one or more
`location {}` blocks describing behaviour for a specific route.
 
Supported directives:
 
| Directive | Scope | Description |
|---|---|---|
| `server_name` | server | Name of the virtual server (informational) |
| `listen` | server | Port the server listens on |
| `host` | server | Interface/IP the server binds to |
| `client_max_body_size` | server | Maximum size (bytes) accepted for a request body |
| `root` | server | Base directory used to resolve requested URLs |
| `error_page` | server | Custom page served for a given error status code |
| `allowed_methods` | server | Default HTTP methods accepted when a location does not define its own |
| `allowed_methods` | location | HTTP methods accepted on this route; overrides the server defaults |
| `default` | location | Default file served when the requested resource is a directory |
| `autoindex` | location | Enables/disables automatic directory listing |
| `return` | location | HTTP redirection (status code + target URL) |
| `cgi` | location | Maps a file extension to a CGI interpreter |
 
An example configuration files (`default.conf`) are included in /config directory and are used to demonstrate every implemented feature during
evaluation.
 
## Resources
 
- [RFC 1945 – Hypertext Transfer Protocol -- HTTP/1.0](https://datatracker.ietf.org/doc/html/rfc1945)
- [RFC 3875 – The Common Gateway Interface (CGI) Version 1.1](https://datatracker.ietf.org/doc/html/rfc3875)
- [MDN Web Docs – HTTP overview](https://developer.mozilla.org/en-US/docs/Web/HTTP)
- [NGINX documentation – `server` and `location` blocks](https://nginx.org/en/docs/http/ngx_http_core_module.html)
- YouTube tutorials
- `man` pages for `poll`, `socket`, `fork`, `execve`, `waitpid` and other functions
- AI was used during this project as a support tool, not as a code
generator for core logic and helping draft and format this README from our existing Makefile, configuration file, and subject requirements.