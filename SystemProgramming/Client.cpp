#include <iostream>
#include <string>
#include <sstream>
#include <windows.h>

#define PIPE_NAME L"\\\\.\\pipe\\FileProcessorPipe"

int main(int argc, char* argv[]) {
    setlocale(LC_ALL, "Russian");

    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <input_file> <max_replacements>" << std::endl;
        return -1;
    }

    std::string fileName = argv[1];
    int maxReplacements = std::stoi(argv[2]);

    std::stringstream ss;
    ss << fileName << " " << maxReplacements;
    std::string data = ss.str();

    HANDLE hPipe = CreateFileW(
        PIPE_NAME,
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL
    );

    if (hPipe == INVALID_HANDLE_VALUE) {
        std::cerr << "Failed to connect to server. Please start the server first" << std::endl;
        std::cerr << "Error code: " << GetLastError() << std::endl;
        return -1;
    }

    DWORD bytesWritten;
    if (!WriteFile(hPipe, data.c_str(), data.length() + 1, &bytesWritten, NULL)) {
        std::cerr << "WriteFile error: " << GetLastError() << std::endl;
        CloseHandle(hPipe);
        return -1;
    }

    char buffer[64];
    DWORD bytesRead;
    if (!ReadFile(hPipe, buffer, sizeof(buffer) - 1, &bytesRead, NULL)) {
        std::cerr << "ReadFile error: " << GetLastError() << std::endl;
        CloseHandle(hPipe);
        return -1;
    }
    buffer[bytesRead] = '\0';

    std::cout << "Processing result: " << buffer << " operations completed" << std::endl;

    CloseHandle(hPipe);
    return 0;
}