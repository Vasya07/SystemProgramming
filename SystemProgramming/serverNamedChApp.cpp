#include <windows.h>
#include <iostream>
using namespace std;

int main()
{
    HANDLE hNamedPipe;

    hNamedPipe = CreateNamedPipeA(
        "\\\\.\\pipe\\demo_pipe",
        PIPE_ACCESS_DUPLEX,
        PIPE_TYPE_MESSAGE | PIPE_WAIT,
        1,
        0,
        0,
        INFINITE,
        NULL
    );

    if (hNamedPipe == INVALID_HANDLE_VALUE)
    {
        cerr << "Create named pipe failed" << endl
            << "The last error code: " << GetLastError() << endl;
        cout << "Press any key to exit";
        cin.get();
        return 0;
    }

    cout << "The server is waiting for connection with a client" << endl;

    if (!ConnectNamedPipe(hNamedPipe, NULL))
    {
        cerr << "The connection failed" << endl
            << "The last error code: " << GetLastError() << endl;
        CloseHandle(hNamedPipe);
        cout << "Press any key to exit";
        cin.get();
        return 0;
    }

    cout << "Client connected! Starting duplex communication" << endl;
    cout << "----------------------------------------" << endl;

    for (int i = 0; i < 5; i++)
    {
        int receivedData;
        DWORD dwBytesRead;

        if (!ReadFile(
            hNamedPipe,
            &receivedData,
            sizeof(receivedData),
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

        cout << "Server received from client: " << receivedData << endl;

        int responseData = receivedData * 2;
        DWORD dwBytesWritten;

        if (!WriteFile(
            hNamedPipe,
            &responseData,
            sizeof(responseData),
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

        cout << "Server sent to client: " << responseData << " (doubled)" << endl;
        cout << "----------------------------------------" << endl;
    }

    CloseHandle(hNamedPipe);

    cout << "Duplex communication completed" << endl;
    cout << "Press any key to exit";
    cin.get();
    return 0;
}