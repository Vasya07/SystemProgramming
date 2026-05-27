#pragma once
#include <string>
#include <fstream>
#include <sstream>
#include <windows.h>

// Чтение текстового файла
inline std::string readFileContent(const std::string& path) {
    // Конвертируем UTF-8 в широкую строку
    int len = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, NULL, 0);
    std::wstring wpath(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, &wpath[0], len);

    std::ifstream file(wpath, std::ios::binary);
    if (!file.is_open()) return "";
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// Запись текстового файла
inline bool writeFileContent(const std::string& path, const std::string& content) {
    int len = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, NULL, 0);
    std::wstring wpath(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, &wpath[0], len);

    std::ofstream file(wpath, std::ios::binary);
    if (!file.is_open()) return false;
    file.write(content.c_str(), content.size());
    return true;
}

// Копирование файла через Windows API
inline bool copyFileUsingAPI(const std::string& src, const std::string& dst) {
    // Конвертируем UTF-8 в широкие строки для Windows API
    int len = MultiByteToWideChar(CP_UTF8, 0, src.c_str(), -1, NULL, 0);
    std::wstring wsrc(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, src.c_str(), -1, &wsrc[0], len);

    len = MultiByteToWideChar(CP_UTF8, 0, dst.c_str(), -1, NULL, 0);
    std::wstring wdst(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, dst.c_str(), -1, &wdst[0], len);

    // COPY_FILE_FAIL_IF_EXISTS = 1 (не перезаписывать существующий)
    return CopyFileW(wsrc.c_str(), wdst.c_str(), FALSE) != 0;
}

// Подсчёт пробелов в файле
inline int countSpacesInFile(const std::string& path) {
    int len = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, NULL, 0);
    std::wstring wpath(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, &wpath[0], len);

    std::ifstream file(wpath);
    if (!file.is_open()) return -1;
    std::string content((std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>());
    int spaces = 0;
    for (char c : content) if (c == ' ') spaces++;
    return spaces;
}