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

    for (int i = 0; i < 5; ++i) {
        float nData;
        cin >> nData;
        _cprintf("The number %.1f is read from the pipe.\n", nData);
    }
    SetEvent(hReadFloat);
    for (int j = 0; j < 5; ++j) {
        Sleep(750);
        cout << (j * 0.1) << endl;
    }
    WaitForSingleObject(hReadText, INFINITE);
    cout << "The process read the text: " << endl;
    char lpszInput[80];
    do {
        Sleep(750);
        cin >> lpszInput;
        _cputs(lpszInput);
        _cputs(" ");
    } while (*lpszInput != '\0');
    cout << "\nThe process finished transmission of data" << endl;
    cout << "Press any key to exit";
    _getch();
    CloseHandle(hReadFloat);
    CloseHandle(hReadText);
    return 0;
}