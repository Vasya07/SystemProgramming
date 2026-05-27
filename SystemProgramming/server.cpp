#include <iostream>
#include <thread>
#include <mutex>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <fstream>
#include "utils.h"

#pragma comment(lib, "ws2_32.lib")

#define PORT 8888
#define BUFFER_SIZE 4096
#define MAX_CLIENTS 64

struct Client {
    SOCKET socket;
    std::string name;
    bool active;
};

Client clients[MAX_CLIENTS];
int clientCount = 0;
std::mutex clientsMutex;
std::mutex historyMutex;

void broadcastMessage(const std::string& msg, SOCKET exclude = INVALID_SOCKET) {
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (int i = 0; i < clientCount; ++i) {
        if (clients[i].active && clients[i].socket != exclude) {
            std::string full = "[BC] " + msg + "\n";
            send(clients[i].socket, full.c_str(), full.size(), 0);
        }
    }
}

void saveChatHistory(const std::string& msg) {
    std::lock_guard<std::mutex> lock(historyMutex);
    std::ofstream log("chat_log.txt", std::ios::app);
    log << msg << std::endl;
}

void addClient(SOCKET sock, const std::string& name) {
    std::lock_guard<std::mutex> lock(clientsMutex);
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
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (int i = 0; i < clientCount; ++i) {
        if (clients[i].active && clients[i].socket == sock) {
            clients[i].active = false;
            break;
        }
    }
}

void handleClient(SOCKET clientSocket) {
    char buffer[BUFFER_SIZE];
    static int idCounter = 0;
    idCounter++;
    std::string clientName = "Client_" + std::to_string(idCounter);

    addClient(clientSocket, clientName);

    std::string welcome = "Commands: /sendfile <path> | /getfile <file> | /countspaces <file> | /msg <text> | /exit\n";
    send(clientSocket, welcome.c_str(), welcome.size(), 0);

    while (true) {
        memset(buffer, 0, BUFFER_SIZE);
        int bytes = recv(clientSocket, buffer, BUFFER_SIZE - 1, 0);
        if (bytes <= 0) break;

        std::string cmd(buffer);

        if (cmd.rfind("/exit", 0) == 0) {
            std::string leave = clientName + " left\n";
            std::cout << leave;
            broadcastMessage(leave);
            break;
        }
        else if (cmd.rfind("/msg ", 0) == 0) {
            std::string text = cmd.substr(5);
            std::string formatted = clientName + ": " + text;
            std::cout << formatted << std::endl;
            saveChatHistory(formatted);
            broadcastMessage(formatted);
            send(clientSocket, "Message sent\n", 14, 0);
        }
        else if (cmd.rfind("/getfile ", 0) == 0) {
            std::string fname = cmd.substr(9);
            std::string content = readFileContent(fname);
            if (content.empty()) {
                send(clientSocket, "ERROR: File not found\n", 23, 0);
            }
            else {
                std::string response = "FILE " + std::to_string(content.size()) + "\n" + content;
                send(clientSocket, response.c_str(), response.size(), 0);
            }
        }
        else if (cmd.rfind("/sendfile ", 0) == 0) {
            std::string arg = cmd.substr(10);
            size_t sep = arg.find(' ');
            if (sep == std::string::npos) {
                send(clientSocket, "ERROR: Usage /sendfile <name> <size>\\n<data>\n", 44, 0);
                continue;
            }
            std::string fname = arg.substr(0, sep);
            std::string rest = arg.substr(sep + 1);
            size_t sizePos = rest.find('\n');
            if (sizePos == std::string::npos) continue;
            int fsize = std::stoi(rest.substr(0, sizePos));
            std::string data = rest.substr(sizePos + 1);

            if ((int)data.size() < fsize) {
                int need = fsize - data.size();
                char more[BUFFER_SIZE];
                int r = recv(clientSocket, more, need, 0);
                if (r > 0) data.append(more, r);
            }

            if (writeFileContent("server_" + fname, data)) {
                send(clientSocket, "File saved\n", 12, 0);
            }
            else {
                send(clientSocket, "File save error\n", 17, 0);
            }
        }
        else if (cmd.rfind("/countspaces ", 0) == 0) {
            std::string fname = cmd.substr(13);
            int spaces = countSpacesInFile(fname);
            if (spaces < 0) {
                send(clientSocket, "ERROR: Cannot open file\n", 25, 0);
            }
            else {
                std::string reply = "Spaces: " + std::to_string(spaces) + "\n";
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

    bind(listenSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));
    listen(listenSocket, SOMAXCONN);

    std::cout << "Server listening on port " << PORT << std::endl;

    while (true) {
        SOCKET clientSocket = accept(listenSocket, nullptr, nullptr);
        if (clientSocket == INVALID_SOCKET) continue;
        std::cout << "New client connected!\n";
        std::thread(handleClient, clientSocket).detach();
    }

    closesocket(listenSocket);
    WSACleanup();
    return 0;
}