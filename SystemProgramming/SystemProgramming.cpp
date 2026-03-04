#include <windows.h>
#include <iostream>
using namespace std;

DWORD WINAPI thread(LPVOID)
{
    int i, j;

    for (j = 0; j < 20; j++)
    {
        for (i = 0; i < 10; i++)
        {
            cout << j << ' ' << flush;
            Sleep(15);
        }
        cout << endl;
    }

    return 0;
}

int main()
{
    int i, j;
    HANDLE hThread;
    DWORD IDThread;
    hThread = CreateThread(NULL, 0, thread, NULL, 0, &IDThread);
    if (hThread == NULL)
        return GetLastError();

    for (j = 0; j < 10; j++)
    {
        for (i = 0; i < 10; i++)
        {
            cout << j << ' ' << flush;
            Sleep(15);
        }
        cout << endl;
    }
    WaitForSingleObject(hThread, INFINITE);
    CloseHandle(hThread);
    return 0;
}