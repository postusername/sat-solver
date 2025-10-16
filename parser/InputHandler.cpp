#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include "InputHandler.h"


std::vector<CNFFile> InputHandler::loadInput(const std::string& path) {
    if (isTarGz(path)) {
        return extractFromTarGz(path);
    } else {
        return loadSingleCNF(path);
    }
}

bool InputHandler::isTarGz(const std::string& path) {
    return path.length() >= 7 && 
           path.substr(path.length() - 7) == ".tar.gz";
}

std::vector<CNFFile> InputHandler::extractFromTarGz(const std::string& path) {
    auto fileList = getTarGzFileList(path);
    std::vector<CNFFile> result;
    
    for (const auto& filename : fileList) {
        if (filename.length() >= 4 && 
            filename.substr(filename.length() - 4) == ".cnf") {
            
            std::string command = "tar -xzOf \"" + path + "\" \"" + filename + "\"";
            FILE* pipe = popen(command.c_str(), "r");
            if (!pipe) {
                throw std::runtime_error("Failed to open pipe for tar command");
            }
            
            std::string content;
            char buffer[4096];
            while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
                content += buffer;
            }
            
            int status = pclose(pipe);
            if (status != 0) {
                throw std::runtime_error("tar command failed for file: " + filename);
            }
            
            result.push_back({filename, content});
        }
    }
    
    return result;
}

std::vector<CNFFile> InputHandler::loadSingleCNF(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + path);
    }
    
    std::string content;
    std::string line;
    while (std::getline(file, line)) {
        content += line + "\n";
    }
    
    return {{path, content}};
}

std::vector<std::string> InputHandler::getTarGzFileList(const std::string& path) {
    std::string command = "tar -tzf \"" + path + "\"";
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) {
        throw std::runtime_error("Failed to get file list from archive");
    }
    
    std::vector<std::string> fileList;
    char buffer[1024];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        std::string filename(buffer);
        // Убираем символ новой строки
        if (!filename.empty() && filename.back() == '\n') {
            filename.pop_back();
        }
        if (!filename.empty()) {
            fileList.push_back(filename);
        }
    }
    
    int status = pclose(pipe);
    if (status != 0) {
        throw std::runtime_error("Failed to list files in archive");
    }
    
    return fileList;
}
