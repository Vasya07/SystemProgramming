#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <iostream>
#include <cstdio>

#define MAP_NAME "Local\\SharedMemory"
#define EVENT_REQUEST "Local\\RequestEvent"
#define EVENT_REPLY "Local\\ReplyEvent"
#define EVENT_EXIT "Local\\ExitEvent"
#define BUFFER_SIZE 4096

using namespace std;

int CountSpaces(const char* filename) {
    HANDLE hFile = CreateFileA(filename, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return -1;

    DWORD fileSize = GetFileSize(hFile, NULL);
    if (fileSize == 0) {
        CloseHandle(hFile);
        return 0;
    }

    char* buffer = new char[fileSize];
    DWORD bytesRead;
    if (!ReadFile(hFile, buffer, fileSize, &bytesRead, NULL)) {
        delete[] buffer;
        CloseHandle(hFile);
        return -1;
    }

    int spaceCount = 0;
    for (DWORD i = 0; i < bytesRead; ++i) {
        if (buffer[i] == ' ') ++spaceCount;
    }

    delete[] buffer;
    CloseHandle(hFile);
    return spaceCount;
}

int main() {
    setlocale(LC_ALL, "Russian");
    HANDLE hEventRequest = CreateEventA(NULL, FALSE, FALSE, EVENT_REQUEST);
    HANDLE hEventReply = CreateEventA(NULL, FALSE, FALSE, EVENT_REPLY);
    HANDLE hEventExit = CreateEventA(NULL, FALSE, FALSE, EVENT_EXIT);

    if (!hEventRequest || !hEventReply || !hEventExit) {
        std::cerr << "Ошибка при создании событий\n";
        return 1;
    }

    HANDLE hMapFile = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, BUFFER_SIZE, MAP_NAME);
    if (!hMapFile) {
        std::cerr << "CreateFileMapping failed\n";
        return 1;
    }

    LPVOID pBuffer = MapViewOfFile(hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, BUFFER_SIZE);
    if (!pBuffer) {
        std::cerr << "MapViewOfFile failed\n";
        CloseHandle(hMapFile);
        return 1;
    }

    std::cout << "Сервер запущен. Ожидаем команд...\n";

    HANDLE events[2] = { hEventRequest, hEventExit };

    while (true) {
        DWORD waitResult = WaitForMultipleObjects(2, events, FALSE, INFINITE);

        if (waitResult == WAIT_OBJECT_0 + 1) {
            std::cout << "Получено событие завершения работы. Завершение работы сервер.\n";
            break;
        }

        if (waitResult == WAIT_OBJECT_0) {
            char* command = (char*)pBuffer;
            std::cout << "Получена команда: " << command << std::endl;

            if (strcmp(command, "exit") == 0) {
                strncpy((char*)pBuffer, "Сервер выключается", BUFFER_SIZE - 1);
                SetEvent(hEventReply);
                break;
            }

            int spaces = CountSpaces(command);
            char result[BUFFER_SIZE];
            if (spaces == -1) {
                snprintf(result, BUFFER_SIZE, "ОШИБКА: Невозможно открыть файл '%s'", command);
            }
            else {
                snprintf(result, BUFFER_SIZE, "Пробелы в '%s': %d", command, spaces);
            }
            strncpy((char*)pBuffer, result, BUFFER_SIZE - 1);
            ((char*)pBuffer)[BUFFER_SIZE - 1] = '\0';
            SetEvent(hEventReply);
        }
    }

    UnmapViewOfFile(pBuffer);
    CloseHandle(hMapFile);
    CloseHandle(hEventRequest);
    CloseHandle(hEventReply);
    CloseHandle(hEventExit);

    return 0;
}