#include <iostream>
#include <windows.h>
#include <string.h>
#include <strsafe.h>
using namespace std;

int main() {
    wchar_t machineName[80];
    wchar_t pipeName[80];
    HANDLE hNamedPipe;
    DWORD dwBytesWritten;
    DWORD dwBytesRead;
    wchar_t pchMessage[80];
    int nMessageLenght;

    wcout << L"Enter a name of the server machine: ";
    wcin >> machineName;
    StringCchPrintfW(pipeName, 80, L"\\\\%s\\pipe\\demo_pipe", machineName);

    hNamedPipe = CreateFileW(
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
        return 0;
    }

    cin.get();
    wcout << L"Input a string: ";
    wcin.getline(pchMessage, 80);
    nMessageLenght = (wcslen(pchMessage) + 1) * sizeof(wchar_t);

    if (!WriteFile(hNamedPipe, pchMessage, nMessageLenght, &dwBytesWritten, NULL)) {
        cerr << "Write file failed: " << endl
            << "The last error code: " << GetLastError() << endl;
        cout << "Press any key to exit";
        cin.get();
        return 0;
    }

    wcout << L"The client sent the message to a server: " << endl << L'\t' << pchMessage << endl;

    if (!ReadFile(hNamedPipe, pchMessage, sizeof(pchMessage), &dwBytesRead, NULL)) {
        cerr << "Read file failed: " << endl
            << "The last error code: " << GetLastError() << endl;
        CloseHandle(hNamedPipe);
        cout << "Press any key to exit";
        cin.get();
        return 0;
    }

    wcout << L"The client received the message from a server: " << endl << L'\t' << pchMessage << endl;
    CloseHandle(hNamedPipe);
    cout << "Press any key to exit";
    cin.get();
    return 0;
}