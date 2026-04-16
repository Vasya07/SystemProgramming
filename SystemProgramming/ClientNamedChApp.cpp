#include <windows.h>
#include <iostream>
using namespace std;

int main()
{
    HANDLE hNamedPipe;

    hNamedPipe = CreateFileA(
        "\\\\.\\pipe\\demo_pipe",
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL
    );

    if (hNamedPipe == INVALID_HANDLE_VALUE)
    {
        cerr << "Connection with the named pipe failed" << endl
            << "The last error code: " << GetLastError() << endl;
        cout << "Press any key to exit";
        cin.get();
        return 0;
    }

    cout << "Client connected to the server" << endl;
    cout << "----------------------------------------" << endl;

    for (int i = 1; i <= 5; i++)
    {
        DWORD dwBytesWritten;

        if (!WriteFile(
            hNamedPipe,
            &i,
            sizeof(i),
            &dwBytesWritten,
            NULL
        ))
        {
            cerr << "Write file failed" << endl
                << "The last error code: " << GetLastError() << endl;
            CloseHandle(hNamedPipe);
            cout << "Press any key to exit";
            cin.get();
            return 0;
        }

        cout << "Client sent to server: " << i << endl;

        int responseData;
        DWORD dwBytesRead;

        if (!ReadFile(
            hNamedPipe,
            &responseData,
            sizeof(responseData),
            &dwBytesRead,
            NULL
        ))
        {
            cerr << "Read file failed" << endl
                << "The last error code: " << GetLastError() << endl;
            CloseHandle(hNamedPipe);
            cout << "Press any key to exit";
            cin.get();
            return 0;
        }

        cout << "Client received from server: " << responseData << endl;
        cout << "----------------------------------------" << endl;
    }

    CloseHandle(hNamedPipe);

    cout << "Duplex communication completed" << endl;
    cout << "Press any key to exit";
    cin.get();
    return 0;
}