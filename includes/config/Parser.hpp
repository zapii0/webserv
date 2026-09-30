#ifndef PARSER_HPP
#define PARSER_HPP

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <cstdlib>


struct LocationConfig
{
	std::string path; 
	std::string default_file; 
	std::vector<std::string> allowed_methods; 
	std::vector<std::string> allowed_content_types;
	bool autoindex;
	int return_code;
	std::string return_url; 

	std::string cgi_ext;
	std::string cgi_path;
	std::string root;
	size_t client_max_body_size;

	LocationConfig() : autoindex(false), return_code(0), client_max_body_size(0) {}// konstruktor domyślny
};


struct ServerConfig
{
	std::string server_name;
	int port; 
	std::string host; 
	size_t client_max_body_size;
	std::string root;
	std::vector<std::string> allowed_methods;
	std::map<int, std::string> error_pages;
	std::vector<LocationConfig> locations;

	ServerConfig() : port(80), host("127.0.0.1"), client_max_body_size(1048576) {} 
};

class Parser
{
	private:
		std::string _filepath;
		std::string trim(const std::string &str);
		void parseServerBlock(std::ifstream &file, ServerConfig &server);
		void parseLocationBlock(std::ifstream &file, LocationConfig &location);

	public:
		Parser(const std::string &filepath); 
		~Parser();

		std::string isConfigFile(std::string &path);
		std::vector<ServerConfig> parse(); 
		void validateConf(const std::vector<ServerConfig> &servers);
};

#endif