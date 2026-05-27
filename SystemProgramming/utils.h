#pragma once
#include <string>
#include <fstream>
#include <sstream>
#include <filesystem>

namespace fs = std::filesystem;

inline std::string readFileContent(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) return "";
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

inline bool writeFileContent(const std::string& path, const std::string& content) {
    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) return false;
    file.write(content.c_str(), content.size());
    return true;
}

inline int countSpacesInFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) return -1;
    std::string content((std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>());
    int spaces = 0;
    for (char c : content) if (c == ' ') spaces++;
    return spaces;
}