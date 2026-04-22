#define _CRT_SECURE_NO_WARNINGS
#undef UNICODE
#undef _UNICODE

#include <iostream>
#include <windows.h>
#include <string.h>
using namespace std;

int main() {
    char machineName[80];
    char pipeName[80];
    HANDLE hNamedPipe;
    DWORD dwBytesWritten;
    DWORD dwBytesRead;
    char pchMessage[256];
    char pchResponse[256];
    int nMessageLenght;

    cout << "Enter a name of the server machine (or '.' for localhost): ";
    cin >> machineName;
    sprintf(pipeName, "\\\\%s\\pipe\\demo_pipe", machineName);

    hNamedPipe = CreateFileA(
        pipeName,
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL);

    if (hNamedPipe == INVALID_HANDLE_VALUE)
    {
        cerr << "Connection with the named pipe failed." << endl
            << "The last error code: " << GetLastError() << endl;
        cout << "Press any key to exit";
        cin.get();
        cin.get();
        return 0;
    }

    cin.get();

    while (true) {
        cout << "\n----------------------------------------" << endl;
        cout << "Input a string (or 'quit' to exit): ";
        cin.getline(pchMessage, 256);

        if (strcmp(pchMessage, "quit") == 0) {
            cout << "Closing connection..." << endl;
            break;
        }

        nMessageLenght = strlen(pchMessage) + 1;
        if (!WriteFile(hNamedPipe, pchMessage, nMessageLenght, &dwBytesWritten, NULL)) {
            cerr << "Write file failed: " << endl
                << "The last error code: " << GetLastError() << endl;
            break;
        }
        cout << "Client sent: " << pchMessage << endl;

        memset(pchResponse, 0, sizeof(pchResponse));
        if (!ReadFile(hNamedPipe, pchResponse, sizeof(pchResponse), &dwBytesRead, NULL)) {
            cerr << "Read file failed: " << endl
                << "The last error code: " << GetLastError() << endl;
            break;
        }

        if (dwBytesRead > 0) {
            cout << "Server replied: " << pchResponse << endl;
        }
    }

    CloseHandle(hNamedPipe);
    cout << "\nPress any key to exit";
    cin.get();
    return 0;
}