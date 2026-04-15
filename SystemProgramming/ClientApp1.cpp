#include <iostream>
#include <windows.h>
#include <conio.h>
using namespace std;

int main() {
    HANDLE hReadFloat, hReadText;
    char lpszReadFloat[] = "ReadFloat";
    char lpszReadText[] = "ReadText";

    hReadFloat = CreateEventA(NULL, FALSE, FALSE, lpszReadFloat);
    hReadText = CreateEventA(NULL, FALSE, FALSE, lpszReadText);

    _cputs("Press any key to start communication\n");
    _getch();

    for (int i = 0; i < 5; ++i) {
        Sleep(750);
        cout << i << endl;
    }

    WaitForSingleObject(hReadFloat, INFINITE);

    for (int j = 0; j < 5; ++j) {
        float nData;
        cin >> nData;
        _cprintf("The number %2.1f is read from the pipe\n", nData);
    }

    SetEvent(hReadText);

    cout << "This is a demo sentence" << endl;
    cout << "The process finished transmission of data" << endl;
    cout << "Press any key to exit";
    _getch();
    CloseHandle(hReadFloat);
    CloseHandle(hReadText);
    return 0;
}