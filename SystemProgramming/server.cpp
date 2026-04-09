#include <windows.h>
#include <iostream>
#include <cstring>
#include <string>

#define MAP_SIZE 4096
#define MUTEX_NAME L"Local\\MyMutex"
#define MAP_NAME L"Local\\MySharedMemory"

using namespace std;

class SharedMemoryServer {
private:
    HANDLE hMapFile;
    HANDLE hMutex;
    LPVOID lpBuffer;
    bool isFirstInstance;

public:
    SharedMemoryServer() : hMapFile(NULL), hMutex(NULL), lpBuffer(NULL), isFirstInstance(false) {}

    bool Initialize() {
        hMutex = CreateMutexW(NULL, FALSE, MUTEX_NAME);
        if (hMutex == NULL) {
            cerr << "Mutex creation error: " << GetLastError() << endl;
            return false;
        }
        hMapFile = OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, MAP_NAME);

        if (hMapFile == NULL) {
            hMapFile = CreateFileMappingW(
                INVALID_HANDLE_VALUE,
                NULL,
                PAGE_READWRITE,
                0,
                MAP_SIZE,
                MAP_NAME
            );

            if (hMapFile == NULL) {
                cerr << "File mapping creation error: " << GetLastError() << endl;
                return false;
            }
            isFirstInstance = true;
            cout << "Server: Created new shared memory" << endl;
        }
        else {
            cout << "Server: Opened existing shared memory" << endl;
        }

        lpBuffer = MapViewOfFile(hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, MAP_SIZE);
        if (lpBuffer == NULL) {
            cerr << "File mapping view error: " << GetLastError() << endl;
            return false;
        }

        if (isFirstInstance) {
            ZeroMemory(lpBuffer, MAP_SIZE);
            strcpy_s((char*)lpBuffer, MAP_SIZE, "Server is running");
        }

        return true;
    }

    void WriteData(const char* data) {
        if (WaitForSingleObject(hMutex, INFINITE) == WAIT_OBJECT_0) {
            strcpy_s((char*)lpBuffer, MAP_SIZE, data);
            cout << "Server wrote: " << data << endl;
            ReleaseMutex(hMutex);
        }
    }

    void ReadData() {
        if (WaitForSingleObject(hMutex, INFINITE) == WAIT_OBJECT_0) {
            char* buffer = (char*)lpBuffer;
            cout << "Server read: " << buffer << endl;
            ReleaseMutex(hMutex);
        }
    }

    void Run() {
        string input;

        cout << "Server started. Commands:" << endl;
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

    ~SharedMemoryServer() {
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

    SharedMemoryServer server;

    if (!server.Initialize()) {
        cerr << "Server initialization error" << endl;
        cout << "\nPress Enter to exit";
        cin.get();
        return 1;
    }

    server.Run();

    return 0;
}