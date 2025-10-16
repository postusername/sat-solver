#include <fstream>
#include <sstream>
#include <stdexcept>

#include "Parser.h"


Formula Parser::parse(const std::string& filename) {
    auto lines = readLines(filename);
    return parseFromLines(lines);
}

Formula Parser::parseFromString(const std::string& content) {
    auto lines = splitIntoLines(content);
    return parseFromLines(lines);
}

Formula Parser::parseFromLines(const std::vector<std::string>& lines) {
    int numVars = 0;
    int numClauses = 0;
    std::vector<std::vector<int>> clauses;
    
    for (const auto& line : lines) {
        if (line.empty() || line[0] == 'c') {
            continue;
        }
        
        if (line[0] == 'p') {
            std::istringstream iss(line);
            std::string p, cnf;
            iss >> p >> cnf >> numVars >> numClauses;
            continue;
        }
        
        auto clause = parseClause(line);
        if (!clause.empty()) {
            clauses.push_back(clause);
        }
    }
    
    return Formula(numVars, clauses);
}

std::vector<std::string> Parser::readLines(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + filename);
    }
    
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(file, line)) {
        lines.push_back(line);
    }
    
    return lines;
}

std::vector<std::string> Parser::splitIntoLines(const std::string& content) {
    std::vector<std::string> lines;
    std::istringstream stream(content);
    std::string line;
    
    while (std::getline(stream, line)) {
        lines.push_back(line);
    }
    
    return lines;
}

std::vector<int> Parser::parseClause(const std::string& line) {
    std::istringstream iss(line);
    std::vector<int> clause;
    int literal;
    
    while (iss >> literal) {
        if (literal == 0) break;
        clause.push_back(literal);
    }
    
    return clause;
}
