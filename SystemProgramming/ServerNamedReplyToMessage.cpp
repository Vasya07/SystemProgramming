#define _CRT_SECURE_NO_WARNINGS
#undef UNICODE
#undef _UNICODE

#include <iostream>
#include <windows.h>
#include <string.h>
using namespace std;

int main() {
    HANDLE hNamedPipe;
    char pchMessage[256];
    char pchReply[256];
    DWORD dwBytesRead;
    DWORD dwBytesWritten;

    hNamedPipe = CreateNamedPipeA(
        "\\\\.\\pipe\\demo_pipe",
        PIPE_ACCESS_DUPLEX,
        PIPE_TYPE_MESSAGE |
        PIPE_READMODE_MESSAGE |
        PIPE_WAIT,
        PIPE_UNLIMITED_INSTANCES,
        512,
        512,
        0,
        NULL);

    if (hNamedPipe == INVALID_HANDLE_VALUE)
    {
        cerr << "Failed to create named pipe." << endl
            << "The last error code: " << GetLastError() << endl;
        cout << "Press any key to exit";
        cin.get();
        return 0;
    }

    cout << "Server is waiting for connection with a client..." << endl;

    if (!ConnectNamedPipe(hNamedPipe, NULL)) {
        cerr << "Failed to connect to client." << endl
            << "The last error code: " << GetLastError() << endl;
        CloseHandle(hNamedPipe);
        cout << "Press any key to exit";
        cin.get();
        return 0;
    }

    cout << "Client connected!" << endl;

    while (true) {
        memset(pchMessage, 0, sizeof(pchMessage));
        if (!ReadFile(hNamedPipe, pchMessage, sizeof(pchMessage), &dwBytesRead, NULL)) {
            DWORD error = GetLastError();
            if (error == ERROR_BROKEN_PIPE) {
                cout << "Client disconnected." << endl;
            }
            else {
                cerr << "Read file failed. Error code: " << error << endl;
            }
            break;
        }

        if (dwBytesRead == 0) {
            cout << "Client disconnected." << endl;
            break;
        }

        cout << "\nClient sent: " << pchMessage << endl;

        if (strcmp(pchMessage, "quit") == 0) {
            cout << "Client requested to quit." << endl;
            break;
        }

        cout << "Enter reply to client (or 'quit' to exit): ";
        cin.getline(pchReply, 256);

        if (strcmp(pchReply, "quit") == 0) {
            cout << "Server quitting..." << endl;
            break;
        }

        DWORD dwReplyLength = strlen(pchReply) + 1;
        if (!WriteFile(hNamedPipe, pchReply, dwReplyLength, &dwBytesWritten, NULL)) {
            cerr << "Write file failed. Error code: " << GetLastError() << endl;
            break;
        }

        cout << "Server sent: " << pchReply << endl;
    }

    DisconnectNamedPipe(hNamedPipe);
    CloseHandle(hNamedPipe);

    cout << "\nPress any key to exit";
    cin.get();
    return 0;
}