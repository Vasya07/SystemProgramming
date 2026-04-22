#include <iostream>
#include <string.h>
#include <windows.h>
using namespace std;

int main() {
    HANDLE hNamedPipe;
    DWORD dwBytesread;
    DWORD dwBytesWrite;
    char pchMessage[80];
    int nMessageLenght;
    hNamedPipe = CreateNamedPipeA(
        "\\\\.\\pipe\\demo_pipe",
        PIPE_ACCESS_DUPLEX,
        PIPE_TYPE_MESSAGE | PIPE_WAIT,
        1,0, 0, INFINITE, NULL
    );
    if (hNamedPipe == INVALID_HANDLE_VALUE) {
        cerr << "Create named pipe failed." << endl << "The last error code: " << GetLastError() << endl;
        CloseHandle(hNamedPipe);
        cout << "Press any key to exit";
        cin.get();
        return 0;
    }
}