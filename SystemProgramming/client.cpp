#include <windows.h>
#include <iostream>
#include <cstring>
#include <string>

#define MAP_SIZE 4096
#define MUTEX_NAME L"Local\\MyMutex"
#define MAP_NAME L"Local\\MySharedMemory"

using namespace std;

class SharedMemoryClient {
private:
    HANDLE hMapFile;
    HANDLE hMutex;
    LPVOID lpBuffer;

public:
    SharedMemoryClient() : hMapFile(NULL), hMutex(NULL), lpBuffer(NULL) {}

    bool Initialize() {
        hMutex = OpenMutexW(SYNCHRONIZE, FALSE, MUTEX_NAME);
        if (hMutex == NULL) {
            cerr << "Mutex opening error. Make sure the server is running" << endl;
            cerr << "Error code: " << GetLastError() << endl;
            return false;
        }

        hMapFile = OpenFileMappingW(
            FILE_MAP_ALL_ACCESS,
            FALSE,
            MAP_NAME
        );

        if (hMapFile == NULL) {
            cerr << "File mapping opening error. Make sure the server is running" << endl;
            cerr << "Error code: " << GetLastError() << endl;
            return false;
        }

        lpBuffer = MapViewOfFile(hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, MAP_SIZE);
        if (lpBuffer == NULL) {
            cerr << "File mapping view error: " << GetLastError() << endl;
            return false;
        }

        return true;
    }

    void WriteData(const char* data) {
        DWORD waitResult = WaitForSingleObject(hMutex, 5000);

        if (waitResult == WAIT_OBJECT_0) {
            strcpy_s((char*)lpBuffer, MAP_SIZE, data);
            cout << "Client wrote: " << data << endl;
            ReleaseMutex(hMutex);
        }
        else if (waitResult == WAIT_TIMEOUT) {
            cout << "Mutex wait timeout" << endl;
        }
        else {
            cout << "Mutex wait error" << endl;
        }
    }

    void ReadData() {
        DWORD waitResult = WaitForSingleObject(hMutex, 5000);

        if (waitResult == WAIT_OBJECT_0) {
            char* buffer = (char*)lpBuffer;
            cout << "Client read: " << buffer << endl;
            ReleaseMutex(hMutex);
        }
        else if (waitResult == WAIT_TIMEOUT) {
            cout << "Mutex wait timeout" << endl;
        }
        else {
            cout << "Mutex wait error" << endl;
        }
    }

    void Run() {
        string input;

        cout << "Client started. Commands:" << endl;
        cout << "write <text> - write data" << endl;
        cout << "read - read data" << endl;
        cout << "exit - exit" << endl;

        while (true) {
            cout << "> ";
            getline(cin, input);

            if (input == "exit") {
                break;
            }
            else if (input.substr(0, 5) == "write") {
                if (input.length() > 6) {
                    WriteData(input.substr(6).c_str());
                }
                else {
                    cout << "Specify text to write" << endl;
                }
            }
            else if (input == "read") {
                ReadData();
            }
            else {
                cout << "Unknown command" << endl;
            }
        }
    }

    ~SharedMemoryClient() {
        if (lpBuffer) {
            UnmapViewOfFile(lpBuffer);
        }
        if (hMapFile) {
            CloseHandle(hMapFile);
        }
        if (hMutex) {
            CloseHandle(hMutex);
        }
    }
};

int main() {
    setlocale(LC_ALL, "Russian");

    SharedMemoryClient client;

    if (!client.Initialize()) {
        cerr << "Client initialization error" << endl;
        cout << "\nMake sure the server is running and press Enter to exit";
        cin.get();
        return 1;
    }

    client.Run();

    return 0;
}