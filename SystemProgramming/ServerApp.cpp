#include <windows.h>
#include <conio.h>
#include <iostream>
using namespace std;

int main() {
    HANDLE hReadPipe, hWritePipe;
    SECURITY_ATTRIBUTES sa = { sizeof(SECURITY_ATTRIBUTES), NULL, TRUE };
    STARTUPINFOA si;
    PROCESS_INFORMATION pi1, pi2;
    char lpszComLine1[] = "ClientApp1.exe";
    char lpszComLine2[] = "ClientApp2.exe";

    if (!CreatePipe(&hReadPipe, &hWritePipe, &sa, 0)) {
        _cputs("Create pipe failed.\n");
        _getch();
        return GetLastError();
    }

    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = hReadPipe;
    si.hStdOutput = hWritePipe;
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);

    if (!CreateProcessA(NULL, lpszComLine1, NULL, NULL, TRUE,
        CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi1)) {
        _cputs("Create process failed\n");
        _getch();
        return GetLastError();
    }

    if (!CreateProcessA(NULL, lpszComLine2, NULL, NULL, TRUE,
        CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi2)) {
        _cputs("Create process failed\n");
        _getch();
        return GetLastError();
    }

    CloseHandle(hReadPipe);
    CloseHandle(hWritePipe);

    _cputs("The clients are created and running\n");
    _cputs("Waiting for clients to finish\n");

    WaitForSingleObject(pi1.hProcess, INFINITE);
    WaitForSingleObject(pi2.hProcess, INFINITE);

    CloseHandle(pi1.hProcess);
    CloseHandle(pi1.hThread);
    CloseHandle(pi2.hProcess);
    CloseHandle(pi2.hThread);

    _cputs("Both clients have finished\n");
    _cputs("Press any key to exit\n");
    _getch();
    return 0;
}