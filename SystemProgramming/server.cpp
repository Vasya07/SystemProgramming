#include <iostream>
#include <thread>
#include <mutex>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <fstream>
#include <windows.h>
#include "utils.h"

#pragma comment(lib, "ws2_32.lib")

#define PORT 8888
#define BUFFER_SIZE 65536
#define MAX_CLIENTS 64

using namespace std;

struct Client {
    SOCKET socket;
    string name;
    bool active;
};

Client clients[MAX_CLIENTS];
int clientCount = 0;
mutex clientsMutex;
mutex historyMutex;

void broadcastMessage(const string& msg, SOCKET exclude = INVALID_SOCKET) {
    lock_guard<mutex> lock(clientsMutex);
    for (int i = 0; i < clientCount; ++i) {
        if (clients[i].active && clients[i].socket != exclude) {
            string full = "[BC] " + msg + "\n";
            send(clients[i].socket, full.c_str(), full.size(), 0);
        }
    }
}

void saveChatHistory(const string& msg) {
    lock_guard<mutex> lock(historyMutex);
    ofstream log("chat_log.txt", ios::app);
    log << msg << endl;
}

void addClient(SOCKET sock, const string& name) {
    lock_guard<mutex> lock(clientsMutex);
    for (int i = 0; i < clientCount; ++i) {
        if (!clients[i].active) {
            clients[i].socket = sock;
            clients[i].name = name;
            clients[i].active = true;
            return;
        }
    }
    if (clientCount < MAX_CLIENTS) {
        clients[clientCount].socket = sock;
        clients[clientCount].name = name;
        clients[clientCount].active = true;
        clientCount++;
    }
}

void removeClient(SOCKET sock) {
    lock_guard<mutex> lock(clientsMutex);
    for (int i = 0; i < clientCount; ++i) {
        if (clients[i].active && clients[i].socket == sock) {
            clients[i].active = false;
            break;
        }
    }
}

// Сохранение бинарных данных в файл
bool saveBinaryFile(const string& path, const char* data, int size) {
    int len = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, NULL, 0);
    wstring wpath(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, &wpath[0], len);

    ofstream file(wpath, ios::binary);
    if (!file.is_open()) return false;
    file.write(data, size);
    return true;
}

void handleClient(SOCKET clientSocket) {
    char buffer[BUFFER_SIZE];
    static int idCounter = 0;
    idCounter++;
    string clientName = "Client_" + to_string(idCounter);

    addClient(clientSocket, clientName);
    cout << clientName << " connected!\n";

    string welcome = "Commands:\n";
    welcome += "  /msg <text> - send message\n";
    welcome += "  /getfile <name> - download file\n";
    welcome += "  /sendfile <size>\\n<data> - upload file\n";
    welcome += "  /countspaces <name> - count spaces\n";
    welcome += "  /exit - disconnect\n";
    send(clientSocket, welcome.c_str(), welcome.size(), 0);

    while (true) {
        memset(buffer, 0, BUFFER_SIZE);
        int bytes = recv(clientSocket, buffer, BUFFER_SIZE - 1, 0);
        if (bytes <= 0) {
            cout << clientName << " disconnected\n";
            break;
        }

        string cmd(buffer, bytes);

        if (cmd.rfind("/exit", 0) == 0) {
            string leave = clientName + " left\n";
            cout << leave;
            broadcastMessage(leave);
            break;
        }
        else if (cmd.rfind("/msg ", 0) == 0) {
            string text = cmd.substr(5);
            string formatted = clientName + ": " + text;
            cout << formatted << endl;
            saveChatHistory(formatted);
            broadcastMessage(formatted);
            send(clientSocket, "Message sent\n", 13, 0);
        }
        else if (cmd.rfind("/getfile ", 0) == 0) {
            string fname = cmd.substr(9);
            // Удаляем \r\n если есть
            while (!fname.empty() && (fname.back() == '\n' || fname.back() == '\r')) fname.pop_back();

            string content = readFileContent(fname);
            if (content.empty()) {
                send(clientSocket, "ERROR: File not found\n", 23, 0);
            }
            else {
                string response = "FILE " + to_string(content.size()) + "\n" + content;
                send(clientSocket, response.c_str(), response.size(), 0);
            }
        }
        else if (cmd.rfind("/sendfile ", 0) == 0) {
            // Формат: /sendfile <filename> <size>\n<data>
            string rest = cmd.substr(10);

            size_t spacePos = rest.find(' ');
            if (spacePos == string::npos) {
                send(clientSocket, "ERROR: Invalid format\n", 23, 0);
                continue;
            }

            string filename = rest.substr(0, spacePos);
            string sizeAndData = rest.substr(spacePos + 1);

            size_t newlinePos = sizeAndData.find('\n');
            if (newlinePos == string::npos) {
                send(clientSocket, "ERROR: Invalid format\n", 23, 0);
                continue;
            }

            int fileSize = stoi(sizeAndData.substr(0, newlinePos));
            string fileData = sizeAndData.substr(newlinePos + 1);

            // Если данные пришли не полностью, дочитываем
            while ((int)fileData.size() < fileSize) {
                int need = fileSize - fileData.size();
                int chunkSize = min(BUFFER_SIZE, need);
                char more[BUFFER_SIZE];
                int r = recv(clientSocket, more, chunkSize, 0);
                if (r <= 0) break;
                fileData.append(more, r);
            }

            string fullPath = "server_" + filename;
            if (saveBinaryFile(fullPath, fileData.c_str(), fileSize)) {
                string msg = "File saved: " + filename + " (" + to_string(fileSize) + " bytes)\n";
                send(clientSocket, msg.c_str(), msg.size(), 0);
                cout << "Received file from " << clientName << ": " << filename << endl;
            }
            else {
                send(clientSocket, "ERROR: Failed to save file\n", 28, 0);
            }
        }
        else if (cmd.rfind("/countspaces ", 0) == 0) {
            string fname = cmd.substr(13);
            while (!fname.empty() && (fname.back() == '\n' || fname.back() == '\r')) fname.pop_back();

            int spaces = countSpacesInFile(fname);
            if (spaces < 0) {
                send(clientSocket, "ERROR: Cannot open file\n", 25, 0);
            }
            else {
                string reply = "Spaces in " + fname + ": " + to_string(spaces) + "\n";
                send(clientSocket, reply.c_str(), reply.size(), 0);
            }
        }
        else {
            send(clientSocket, "Unknown command\n", 17, 0);
        }
    }

    closesocket(clientSocket);
    removeClient(clientSocket);
}

int main() {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET listenSocket = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(PORT);

    if (bind(listenSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed!\n";
        WSACleanup();
        return 1;
    }

    listen(listenSocket, SOMAXCONN);
    cout << "Server listening on port " << PORT << endl;

    while (true) {
        SOCKET clientSocket = accept(listenSocket, nullptr, nullptr);
        if (clientSocket == INVALID_SOCKET) continue;
        thread(handleClient, clientSocket).detach();
    }

    closesocket(listenSocket);
    WSACleanup();
    return 0;
}