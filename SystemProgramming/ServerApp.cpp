#include <windows.h>
#include <conio.h>
#include <iostream>
using namespace std;

int main() {
    HANDLE hReadPipe1, hWritePipe1; 
    HANDLE hReadPipe2, hWritePipe2;
    SECURITY_ATTRIBUTES sa = { sizeof(SECURITY_ATTRIBUTES), NULL, TRUE };
    STARTUPINFOA si1, si2;
    PROCESS_INFORMATION pi1, pi2;
    char lpszComLine1[] = "ClientApp1.exe";
    char lpszComLine2[] = "ClientApp2.exe";

    if (!CreatePipe(&hReadPipe1, &hWritePipe1, &sa, 0)) {
        _cputs("Create pipe 1 failed.\n");
        _getch();
        return GetLastError();
    }

    if (!CreatePipe(&hReadPipe2, &hWritePipe2, &sa, 0)) {
        _cputs("Create pipe 2 failed.\n");
        _getch();
        return GetLastError();
    }

    ZeroMemory(&si1, sizeof(si1));
    si1.cb = sizeof(si1);
    si1.dwFlags = STARTF_USESTDHANDLES;
    si1.hStdOutput = hWritePipe1;
    si1.hStdInput = hReadPipe2;
    si1.hStdError = GetStdHandle(STD_ERROR_HANDLE);

    ZeroMemory(&si2, sizeof(si2));
    si2.cb = sizeof(si2);
    si2.dwFlags = STARTF_USESTDHANDLES;
    si2.hStdOutput = hWritePipe2;
    si2.hStdInput = hReadPipe1;
    si2.hStdError = GetStdHandle(STD_ERROR_HANDLE);

    if (!CreateProcessA(NULL, lpszComLine1, NULL, NULL, TRUE,
        CREATE_NEW_CONSOLE, NULL, NULL, &si1, &pi1)) {
        _cputs("Create process ClientApp1 failed\n");
        _getch();
        return GetLastError();
    }

    if (!CreateProcessA(NULL, lpszComLine2, NULL, NULL, TRUE,
        CREATE_NEW_CONSOLE, NULL, NULL, &si2, &pi2)) {
        _cputs("Create process ClientApp2 failed\n");
        _getch();
        return GetLastError();
    }

    CloseHandle(hWritePipe1);
    CloseHandle(hReadPipe1);
    CloseHandle(hWritePipe2);
    CloseHandle(hReadPipe2);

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