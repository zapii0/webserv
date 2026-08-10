#ifndef REQUESTPARSER_HPP
#define REQUESTPARSER_HPP

#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include <cstdlib>
#include "../ClientContext.hpp"

class RequestParser
{
	private:
		std::string _raw_request;
		bool _is_valid;

	public:
		RequestParser(const std::string &request, ClientContext &client); //clientContext.raw_buffer ClientContext
		~RequestParser();

		void parseRequest(ClientContext &client);
		void parseFirstLine(ClientContext &client);
		std::vector<std::string> splitBySpace(const std::string &line) const;
};

#endif