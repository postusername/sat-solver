#pragma once

#include <string>
#include <vector>


struct CNFFile {
    std::string filename;
    std::string content;
};

class InputHandler {
public:
    static std::vector<CNFFile> loadInput(const std::string& path);
    
private:
    static bool isTarGz(const std::string& path);
    static std::vector<CNFFile> extractFromTarGz(const std::string& path);
    static std::vector<CNFFile> loadSingleCNF(const std::string& path);
    static std::vector<std::string> getTarGzFileList(const std::string& path);
};
