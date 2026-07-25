#include "../includes/config/Parser.hpp"

Parser::Parser(const std::string& filepath) : _filepath(filepath) {}

Parser::~Parser() {}

std::vector<ServerConfig> Parser::parse()
{
	std::vector<ServerConfig> servers;
	std::ifstream file(_filepath.c_str());

    if (!file.is_open()) {
        throw std::runtime_error("Error: Could not open configuration file: " + _filepath);
    }
	//tu bedzie getline - usuwanie komentarzy, spacji tabów, trimowanie i wpisywanie do kolejnych funkcji parsujących
	file.close();
	return servers;
}