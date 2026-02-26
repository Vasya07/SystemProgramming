#include <iostream>
#include <thread>
#include <string>
#include <mutex>
#include <fstream>
#include <sstream>
#include <cstring>
#define _CRT_SECURE_NO_WARNINGS

struct FileData {
    char filename[256];
    char* content;
    size_t size;
    bool processed;
    char error[256];

    FileData() : content(nullptr), size(0), processed(false) {
        filename[0] = '\0';
        error[0] = '\0';
    }

    ~FileData() {
        delete[] content;
    }
};

FileData* g_files = nullptr;
int g_fileCount = 0;
std::mutex g_mutex;

void ProcessFile(int index) {
    char filename[256];
    int fileIndex = index;

    {
        std::lock_guard<std::mutex> lock(g_mutex);
        if (index >= 0 && index < g_fileCount) {
            strncpy(filename, g_files[index].filename, sizeof(filename) - 1);
            filename[sizeof(filename) - 1] = '\0';
            fileIndex = index;
        }
        else {
            return;
        }
    }

    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    char* content = nullptr;
    size_t size = 0;
    char error[256] = { 0 };

    if (file.is_open()) {
        size = file.tellg();
        file.seekg(0, std::ios::beg);
        content = new char[size + 1];
        file.read(content, size);
        content[size] = '\0';
        file.close();
    }
    else {
        snprintf(error, sizeof(error), "Не удалось открыть файл: %s", filename);
    }
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        if (fileIndex >= 0 && fileIndex < g_fileCount) {
            delete[] g_files[fileIndex].content;

            g_files[fileIndex].content = content;
            g_files[fileIndex].size = size;
            g_files[fileIndex].processed = true;

            if (error[0] != '\0') {
                strncpy(g_files[fileIndex].error, error, sizeof(g_files[fileIndex].error) - 1);
                g_files[fileIndex].error[sizeof(g_files[fileIndex].error) - 1] = '\0';
            }
        }
        else {
            delete[] content;
        }
    }
}

int main(int argc, char* argv[]) {
    setlocale(LC_ALL, "Russian");
    if (argc < 2) {
        std::cerr << "Использование: " << argv[0] << " файл1 [файл2 файл3 ...]" << std::endl;
        return 1;
    }

    g_fileCount = argc - 1;
    g_files = new FileData[g_fileCount];
    for (int i = 0; i < g_fileCount; ++i) {
        strncpy(g_files[i].filename, argv[i + 1], sizeof(g_files[i].filename) - 1);
        g_files[i].filename[sizeof(g_files[i].filename) - 1] = '\0';
    }
    std::thread** threads = new std::thread * [g_fileCount];

    for (int i = 0; i < g_fileCount; ++i) {
        threads[i] = new std::thread(ProcessFile, i);
    }
    for (int i = 0; i < g_fileCount; ++i) {
        threads[i]->join();
        delete threads[i];
    }

    delete[] threads;
    for (int i = 0; i < g_fileCount; ++i) {
        std::cout << "Файл " << i + 1 << ": " << g_files[i].filename << std::endl;

        if (g_files[i].error[0] == '\0') {
            std::cout << "  Размер: " << g_files[i].size << " байт" << std::endl;
            std::cout << "  Обработан: " << (g_files[i].processed ? "да" : "нет") << std::endl;
            if (g_files[i].content != nullptr && g_files[i].size > 0) {
                size_t previewSize = (g_files[i].size < 100) ? g_files[i].size : 100;
                std::cout << "  Содержимое (первые " << previewSize << " байт): " << std::endl;
                std::cout.write(g_files[i].content, previewSize);
                std::cout << std::endl;
            }
        }
        else {
            std::cout << "  Ошибка: " << g_files[i].error << std::endl;
        }
        std::cout << std::endl;
    }
    delete[] g_files;
    return 0;
}