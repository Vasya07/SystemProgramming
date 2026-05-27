#include <iostream>
#include <string>
#include <thread>
#include <winsock2.h>
#include <ws2tcpip.h>
#include "utils.h"

#pragma comment(lib, "ws2_32.lib")

#define PORT 8888
#define BUFFER_SIZE 4096

using namespace std;

bool clientRunning = true;

void receiveLoop(SOCKET sock) {
    char buffer[BUFFER_SIZE];
    while (clientRunning) {
        memset(buffer, 0, BUFFER_SIZE);
        int bytes = recv(sock, buffer, BUFFER_SIZE - 1, 0);
        if (bytes <= 0) {
            cout << "Connection lost!\n";
            clientRunning = false;
            break;
        }
        cout << buffer;
    }
}

int main() {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    if (connect(sock, (sockaddr*)&serverAddr, sizeof(serverAddr)) != 0) {
        cout << "Failed to connect to server\n";
        WSACleanup();
        return 1;
    }

    thread receiver(receiveLoop, sock);

    string input;
    while (clientRunning) {
        getline(cin, input);

        if (input == "/exit") {
            send(sock, "/exit", 5, 0);
            clientRunning = false;
            break;
        }
        else if (input.rfind("/getfile ", 0) == 0) {
            send(sock, input.c_str(), input.size(), 0);

            char buf[BUFFER_SIZE];
            int r = recv(sock, buf, BUFFER_SIZE - 1, 0);
            if (r <= 0) {
                cout << "Server error\n";
                continue;
            }
            buf[r] = 0;
            string resp(buf);

            if (resp.rfind("FILE ", 0) == 0) {
                size_t pos = resp.find('\n');
                if (pos == string::npos) {
                    cout << "Invalid file response\n";
                    continue;
                }
                int size = stoi(resp.substr(5, pos - 5));
                string content = resp.substr(pos + 1);

                if ((int)content.size() < size) {
                    int need = size - content.size();
                    char more[BUFFER_SIZE];
                    int rr = recv(sock, more, need, 0);
                    if (rr > 0) content.append(more, rr);
                }

                string fname = input.substr(9);
                if (writeFileContent("client_" + fname, content)) {
                    cout << "File saved as client_" << fname << endl;
                }
                else {
                    cout << "Failed to save file\n";
                }
            }
            else {
                cout << resp;
            }
        }
        else if (input.rfind("/sendfile ", 0) == 0) {
            string fname = input.substr(10);
            string content = readFileContent(fname);

            if (content.empty()) {
                cout << "Local file not found\n";
                continue;
            }

            string cmd = "/sendfile " + fname + " " + to_string(content.size()) + "\n" + content;
            send(sock, cmd.c_str(), cmd.size(), 0);

            char resp[BUFFER_SIZE];
            int r = recv(sock, resp, BUFFER_SIZE - 1, 0);
            if (r > 0) {
                resp[r] = 0;
                cout << resp;
            }
        }
        else if (input.rfind("/countspaces ", 0) == 0) {
            send(sock, input.c_str(), input.size(), 0);

            char resp[BUFFER_SIZE];
            int r = recv(sock, resp, BUFFER_SIZE - 1, 0);
            if (r > 0) {
                resp[r] = 0;
                cout << resp;
            }
        }
        else if (input.rfind("/msg ", 0) == 0) {
            send(sock, input.c_str(), input.size(), 0);
        }
        else {
            cout << "Unknown command. Available commands: /msg, /getfile, /sendfile, /countspaces, /exit\n";
        }
    }

    receiver.join();
    closesocket(sock);
    WSACleanup();
    return 0;
}