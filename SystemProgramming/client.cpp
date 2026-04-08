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

int main() {
    setlocale(LC_ALL, "Russian");
    HANDLE hEventRequest = OpenEventA(EVENT_MODIFY_STATE, FALSE, EVENT_REQUEST);
    HANDLE hEventReply = OpenEventA(SYNCHRONIZE, FALSE, EVENT_REPLY);
    HANDLE hEventExit = OpenEventA(EVENT_MODIFY_STATE, FALSE, EVENT_EXIT);

    if (!hEventRequest || !hEventReply || !hEventExit) {
        cerr << "Events could not be opened. First, start the server\n";
        return 1;
    }

    HANDLE hMapFile = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, MAP_NAME);
    if (!hMapFile) {
        cerr << "OpenFileMapping failed\n";
        return 1;
    }

    LPVOID pBuffer = MapViewOfFile(hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, BUFFER_SIZE);
    if (!pBuffer) {
        cerr << "MapViewOfFile failed\n";
        CloseHandle(hMapFile);
        return 1;
    }

    cout << "Client is running. Enter the file name (or 'exit'):\n";

    char input[BUFFER_SIZE];
    while (true) {
        cout << "> ";
        cin.getline(input, BUFFER_SIZE);
        strncpy((char*)pBuffer, input, BUFFER_SIZE - 1);
        ((char*)pBuffer)[BUFFER_SIZE - 1] = '\0';

        if (strcmp(input, "exit") == 0) {
            SetEvent(hEventExit);
            SetEvent(hEventRequest);
            cout << "Sent exit command. Shutting down server\n";
            WaitForSingleObject(hEventReply, 5000);
            break;
        }

        SetEvent(hEventRequest);
        DWORD waitResult = WaitForSingleObject(hEventReply, 5000);

        if (waitResult == WAIT_OBJECT_0) {
            cout << "Server response: " << (char*)pBuffer << endl;
        }
        else if (waitResult == WAIT_TIMEOUT) {
            cout << "Server timeout (5 seconds)!" << endl;
            break;
        }
        else {
            cout << "Wait failed!" << endl;
            break;
        }
    }

    UnmapViewOfFile(pBuffer);
    CloseHandle(hMapFile);
    CloseHandle(hEventRequest);
    CloseHandle(hEventReply);
    CloseHandle(hEventExit);

    return 0;
}