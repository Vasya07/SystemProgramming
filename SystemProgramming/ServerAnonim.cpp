#include <windows.h>
#include <conio.h>
#include <iostream>
#include <tchar.h>

using namespace std;

int main() {
    HANDLE hReadPipe, hWritePipe;
    HANDLE hReadPipeClient, hWritePipeClient;
    SECURITY_ATTRIBUTES sa = { sizeof(SECURITY_ATTRIBUTES), NULL, TRUE };
    HANDLE hEnableRead = CreateEventA(NULL, FALSE, FALSE, "EnableRead");

    if (!hEnableRead) {
        cerr << "Event creation error: " << GetLastError() << endl;
        _getch();
        return 1;
    }

    if (!CreatePipe(&hReadPipe, &hWritePipeClient, &sa, 0)) {
        cerr << "Failed to create first pipe: " << GetLastError() << endl;
        _getch();
        return 2;
    }

    if (!CreatePipe(&hReadPipeClient, &hWritePipe, &sa, 0)) {
        cerr << "Failed to create second pipe: " << GetLastError() << endl;
        _getch();
        return 3;
    }

    char cmdLine[256];
    sprintf_s(cmdLine, "ClientAnonim.exe %d %d",
        (int)hWritePipeClient, (int)hReadPipeClient);

    STARTUPINFOA si = { sizeof(STARTUPINFOA) };
    PROCESS_INFORMATION pi;
    cout << "Starting client" << endl;

    if (!CreateProcessA(
        NULL,
        cmdLine,
        NULL,
        NULL,
        TRUE,
        CREATE_NEW_CONSOLE,
        NULL,
        NULL,
        &si,
        &pi))
    {
        cerr << "Failed to start client: " << GetLastError() << endl;
        _getch();
        return GetLastError();
    }

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    cout << "Server is running. Starting data exchange" << endl;

    for (int i = 0; i < 10; i++) {
        int nData;
        DWORD dwBytesRead;
        if (!ReadFile(hReadPipe, &nData, sizeof(nData), &dwBytesRead, NULL)) {
            cerr << "Pipe read error: " << GetLastError() << endl;
            _getch();
            return GetLastError();
        }

        cout << "Server read number: " << nData << endl;
    }
    cout << "Server finished reading from client" << endl;
    SetEvent(hEnableRead);
    cout << "Signal sent to client: you can start reading" << endl;

    for (int i = 0; i < 10; i++) {
        DWORD dwBytesWritten;
        if (!WriteFile(hWritePipe, &i, sizeof(i), &dwBytesWritten, NULL)) {
            cerr << "Pipe write error: " << GetLastError() << endl;
            _getch();
            return GetLastError();
        }
        cout << "Server sent number: " << i << endl;
    }
    cout << "Server finished sending to client" << endl;
    cout << "Data exchange completed. Press any key to exit" << endl;
    _getch();

    CloseHandle(hReadPipe);
    CloseHandle(hWritePipe);
    CloseHandle(hReadPipeClient);
    CloseHandle(hWritePipeClient);
    CloseHandle(hEnableRead);
    return 0;
}