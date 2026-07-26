#include "../../includes/config/Parser.hpp"

Parser::Parser(const std::string &filepath) : _filepath(filepath) {}

Parser::~Parser() {}

std::string Parser::trim(const std::string &str)
{
	int first_index = str.find_first_not_of(" \t\r\n");
	if (first_index == std::string::npos)
		return "";
	size_t last_index = str.find_last_not_of(" \t\r\n");

	return str.substr(first_index, (last_index - first_index + 1));
}

void Parser::parseServerBlock(std::ifstream &file, ServerConfig &server)
{
	std::string line;

	while (std::getline(file, line))
	{
		line = trim(line);
		if (line.empty())
			continue;

		if (line == "}") // jak dojdzie do końca server{}
			break;

		std::string word;
		size_t space = line.find(' ');
		if (space != std::string::npos)
			word = line.substr(0, space);
		else
			word = line;

		if (word == "server_name")
		{
			std::string new_word = line.substr(space + 1);
			server.server_name = trim(new_word);
		}
		else if (word == "listen")
		{
			std::string port_str = line.substr(space + 1);
			server.port = std::atoi(port_str.c_str());
		}
		else if (word == "host")
		{
			std::string new_word = line.substr(space + 1);
			server.host = trim(new_word);
		}
		else if (word == "client_max_body_size")
		{
			std::string size_str = line.substr(space + 1);
			server.client_max_body_size = std::atoi(size_str.c_str());
		}
		else if (word == "root")
		{
			std::string new_word = line.substr(space + 1);
			server.root = trim(new_word);
		}
		else if (word == "error_page")
		{
			std::string new_word = line.substr(space + 1);
			size_t next_space = new_word.find(' ');
			if (next_space != std::string::npos)
			{
				int code = std::atoi(new_word.substr(0, next_space).c_str());
				std::string file_path = new_word.substr(next_space + 1);
				std::string trimmed_path = trim(file_path);
				if (!trimmed_path.empty() && trimmed_path[trimmed_path.size() - 1] == ';')
					trimmed_path.erase(trimmed_path.size() - 1); // usuwanięcie średnika

				server.error_pages[code] = trimmed_path;
			}
		}
		else if (word == "location")
		{
			std::string new_word = line.substr(space + 1);
			size_t path_space = new_word.find(' ');
			std::string path;
			if (path_space != std::string::npos)
				path = new_word.substr(0, path_space);
			else
				path = new_word; // jeżeli nie ma spacji - ścieżka
			if (!path.empty() && path[path.length() - 1] == '{') // jeszcze mogła być klamra
				path = path.substr(0, path.length() - 1);
			path = trim(path);
			// tu będzie odsyłać do funkcji która będzie wpisywać informacje do location
		}
	}
}

std::vector<ServerConfig> Parser::parse()
{
	std::vector<ServerConfig> servers;
	std::ifstream file(_filepath.c_str());

	if (!file.is_open())
	{
		throw std::runtime_error("Error: Could not open configuration file: " + _filepath);
	}
	std::string line;
	while (std::getline(file, line))
	{
		line = trim(line);
		if (line.empty())
			continue;
		if (line == "server {")
		{
			ServerConfig server;
			parseServerBlock(file, server);
			servers.push_back(server);
		}
	}
	file.close();
	return servers;
}