#pragma once

#include <string>

#include "Formula.h"


class Parser {
public:
    static Formula parse(const std::string& filename);
    static Formula parseFromString(const std::string& content);
    
private:
    static std::vector<std::string> readLines(const std::string& filename);
    static std::vector<std::string> splitIntoLines(const std::string& content);
    static Formula parseFromLines(const std::vector<std::string>& lines);
    static std::vector<int> parseClause(const std::string& line);
};
