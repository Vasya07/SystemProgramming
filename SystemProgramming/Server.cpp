#include <iostream>
#include <string>
#include <sstream>
#include <windows.h>

#define PIPE_NAME L"\\\\.\\pipe\\FileProcessorPipe"


int ProcessFile(const std::string& inputFileName, int maxReplacements) {
    std::string outputFileName = inputFileName;
    size_t dotPos = outputFileName.find_last_of('.');
    if (dotPos != std::string::npos)
        outputFileName = outputFileName.substr(0, dotPos);
    outputFileName += ".dat";

    HANDLE hInFile = CreateFileA(
        inputFileName.c_str(),
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hInFile == INVALID_HANDLE_VALUE) {
        return -1;
    }

    HANDLE hOutFile = CreateFileA(
        outputFileName.c_str(),
        GENERIC_WRITE,
        0,
        NULL,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hOutFile == INVALID_HANDLE_VALUE) {
        CloseHandle(hInFile);
        return -1;
    }

    char buffer[4096];
    char outBuffer[16384];
    DWORD bytesRead, bytesWritten;
    int replacementsDone = 0;
    int outPos = 0;

    while (ReadFile(hInFile, buffer, sizeof(buffer), &bytesRead, NULL) && bytesRead > 0) {
        for (DWORD i = 0; i < bytesRead; i++) {
            char ch = buffer[i];

            if (replacementsDone < maxReplacements && isalpha(static_cast<unsigned char>(ch))) {
                std::string asciiCode = "{" + std::to_string(static_cast<int>(static_cast<unsigned char>(ch))) + "}";
                for (char c : asciiCode) {
                    outBuffer[outPos++] = c;
                }
                replacementsDone++;
            }
            else {
                outBuffer[outPos++] = ch;
            }

            if (outPos >= sizeof(outBuffer) - 256) {
                WriteFile(hOutFile, outBuffer, outPos, &bytesWritten, NULL);
                outPos = 0;
            }
        }
    }

    if (outPos > 0) {
        WriteFile(hOutFile, outBuffer, outPos, &bytesWritten, NULL);
    }

    CloseHandle(hInFile);
    CloseHandle(hOutFile);

    return replacementsDone;
}

int main() {
    setlocale(LC_ALL, "Russian");

    HANDLE hPipe;
    char buffer[512];
    DWORD bytesRead, bytesWritten;

    hPipe = CreateNamedPipeW(
        PIPE_NAME,
        PIPE_ACCESS_DUPLEX,
        PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
        1,
        512, 512,
        0,
        NULL
    );

    if (hPipe == INVALID_HANDLE_VALUE) {
        std::cerr << "CreateNamedPipe error: " << GetLastError() << std::endl;
        return -1;
    }

    std::cout << "Server waiting for client connection..." << std::endl;

    if (!ConnectNamedPipe(hPipe, NULL)) {
        std::cerr << "ConnectNamedPipe error: " << GetLastError() << std::endl;
        CloseHandle(hPipe);
        return -1;
    }

    std::cout << "Client connected" << std::endl;

    if (!ReadFile(hPipe, buffer, sizeof(buffer) - 1, &bytesRead, NULL)) {
        std::cerr << "ReadFile error: " << GetLastError() << std::endl;
        CloseHandle(hPipe);
        return -1;
    }
    buffer[bytesRead] = '\0';

    std::string data(buffer);
    std::stringstream ss(data);
    std::string fileName;
    int maxReplacements;
    ss >> fileName >> maxReplacements;

    std::cout << "Processing file: " << fileName << " (limit: " << maxReplacements << ")" << std::endl;

    int result = ProcessFile(fileName, maxReplacements);
    std::string response = std::to_string(result);

    WriteFile(hPipe, response.c_str(), response.length() + 1, &bytesWritten, NULL);

    std::cout << "Result sent: " << response << std::endl;

    FlushFileBuffers(hPipe);
    DisconnectNamedPipe(hPipe);
    CloseHandle(hPipe);

    return 0;
}