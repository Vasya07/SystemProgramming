#include <windows.h>
#include <conio.h>
#include <iostream>

using namespace std;

int main(int argc, char* argv[]) {
    HANDLE hWritePipe, hReadPipe;
    HANDLE hEnableRead;
    hEnableRead = OpenEventA(EVENT_ALL_ACCESS, FALSE, "EnableRead");
    hWritePipe = (HANDLE)atoi(argv[1]);
    hReadPipe = (HANDLE)atoi(argv[2]);
    cout << "Press any key to start conversation" << endl;
    _getch();

    for (int i = 0; i < 10; i++) {
        DWORD dwBytesWritten;
        if (!WriteFile(hWritePipe, &i, sizeof(i), &dwBytesWritten, NULL))
        {
            cout << "Write to pipe failed" << endl;
            cout << "Press any key to exit";
            _getch();
            return GetLastError();
        }
        cout << "Client sent number: " << i << endl;
    }
    cout << "Client finished sending data" << endl;
    cout << "\nWaiting for signal from server" << endl;
    WaitForSingleObject(hEnableRead, INFINITE);
    cout << "Signal received! Starting to read" << endl;

    for (int j = 0; j < 10; j++) {
        int nData;
        DWORD dwBytesRead;
        if (!ReadFile(hReadPipe, &nData, sizeof(nData), &dwBytesRead, NULL)) {
            cout << "Read from pipe failed" << endl;
            cout << "Press any key to exit";
            _getch();
            return GetLastError();
        }
        cout << "Client read number: " << nData << endl;
    }
    cout << "Client finished reading data" << endl;
    cout << "\nPress any key to exit";
    _getch();
    CloseHandle(hWritePipe);
    CloseHandle(hReadPipe);
    CloseHandle(hEnableRead);
    return 0;
}