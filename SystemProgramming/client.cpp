#include <iostream>
#include <string>
#include <thread>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <fstream>
#include <sstream>
#include "utils.h"

#pragma comment(lib, "ws2_32.lib")

#define PORT 8888
#define BUFFER_SIZE 65536

using namespace std;

bool clientRunning = true;

// Конвертация CP866 -> UTF-8
string cp866_to_utf8(const string& str) {
    int len = MultiByteToWideChar(866, 0, str.c_str(), -1, NULL, 0);
    wstring wstr(len, L'\0');
    MultiByteToWideChar(866, 0, str.c_str(), -1, &wstr[0], len);

    len = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, NULL, 0, NULL, NULL);
    string result(len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, &result[0], len, NULL, NULL);

    if (!result.empty() && result.back() == '\0') result.pop_back();
    return result;
}

// Конвертация UTF-8 -> CP866
string utf8_to_cp866(const string& str) {
    int len = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, NULL, 0);
    wstring wstr(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &wstr[0], len);

    len = WideCharToMultiByte(866, 0, wstr.c_str(), -1, NULL, 0, NULL, NULL);
    string result(len, '\0');
    WideCharToMultiByte(866, 0, wstr.c_str(), -1, &result[0], len, NULL, NULL);

    if (!result.empty() && result.back() == '\0') result.pop_back();
    return result;
}

// Чтение бинарного файла в string
string readBinaryFileToString(const string& path) {
    int len = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, NULL, 0);
    wstring wpath(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, &wpath[0], len);

    ifstream file(wpath, ios::binary | ios::ate);
    if (!file.is_open()) return "";

    streamsize size = file.tellg();
    file.seekg(0, ios::beg);

    string data(size, '\0');
    if (file.read(&data[0], size)) {
        return data;
    }
    return "";
}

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
        cout << utf8_to_cp866(string(buffer, bytes));
    }
}

int main() {
    SetConsoleOutputCP(866);
    SetConsoleCP(866);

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

    cout << "Connected to server!\n";
    cout << "Type /help for commands\n";

    thread receiver(receiveLoop, sock);

    string input;
    while (clientRunning) {
        cout << "\n> ";
        getline(cin, input);

        if (input.empty()) continue;

        if (input == "/exit") {
            send(sock, "/exit", 5, 0);
            clientRunning = false;
            break;
        }
        else if (input.rfind("/getfile ", 0) == 0) {
            string fname = input.substr(9);
            if (fname.front() == '"' && fname.back() == '"') {
                fname = fname.substr(1, fname.length() - 2);
            }

            string utf8_cmd = cp866_to_utf8("/getfile " + fname);
            send(sock, utf8_cmd.c_str(), utf8_cmd.size(), 0);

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

                if (writeFileContent("client_" + fname, content)) {
                    cout << "File saved as client_" << fname << " (" << content.size() << " bytes)\n";
                }
                else {
                    cout << "Failed to save file\n";
                }
            }
            else {
                cout << utf8_to_cp866(resp);
            }
        }
        else if (input.rfind("/sendfile ", 0) == 0) {
            // Формат: /sendfile "source_path" destination_name
            string args = input.substr(10);

            string srcFile, dstFile;

            // Парсим аргументы
            if (args.front() == '"') {
                size_t endQuote = args.find('"', 1);
                if (endQuote != string::npos) {
                    srcFile = args.substr(1, endQuote - 1);
                    size_t spaceAfter = args.find_first_not_of(' ', endQuote + 1);
                    if (spaceAfter != string::npos) {
                        dstFile = args.substr(spaceAfter);
                        // Удаляем возможные кавычки вокруг dstFile
                        if (dstFile.front() == '"' && dstFile.back() == '"') {
                            dstFile = dstFile.substr(1, dstFile.length() - 2);
                        }
                    }
                }
            }
            else {
                size_t spacePos = args.find(' ');
                if (spacePos != string::npos) {
                    srcFile = args.substr(0, spacePos);
                    dstFile = args.substr(spacePos + 1);
                }
            }

            if (srcFile.empty() || dstFile.empty()) {
                cout << "Usage: /sendfile \"C:\\path\\file.mp3\" destination.mp3\n";
                continue;
            }

            // Читаем файл
            string utf8_src = cp866_to_utf8(srcFile);
            string fileData = readBinaryFileToString(utf8_src);

            if (fileData.empty()) {
                cout << "File not found or empty: " << srcFile << endl;
                continue;
            }

            cout << "Reading file: " << srcFile << " (" << fileData.size() << " bytes)\n";

            // Формируем команду: /sendfile dstName size\n data
            string cmd = "/sendfile " + dstFile + " " + to_string(fileData.size()) + "\n" + fileData;

            cout << "Sending file to server...\n";
            send(sock, cmd.c_str(), cmd.size(), 0);

            // Ждём ответ
            char resp[BUFFER_SIZE];
            int r = recv(sock, resp, BUFFER_SIZE - 1, 0);
            if (r > 0) {
                resp[r] = 0;
                cout << utf8_to_cp866(resp);
            }
        }
        else if (input.rfind("/countspaces ", 0) == 0) {
            string utf8_cmd = cp866_to_utf8(input);
            send(sock, utf8_cmd.c_str(), utf8_cmd.size(), 0);

            char resp[BUFFER_SIZE];
            int r = recv(sock, resp, BUFFER_SIZE - 1, 0);
            if (r > 0) {
                resp[r] = 0;
                cout << utf8_to_cp866(resp);
            }
        }
        else if (input.rfind("/msg ", 0) == 0) {
            string utf8_cmd = cp866_to_utf8(input);
            send(sock, utf8_cmd.c_str(), utf8_cmd.size(), 0);
        }
        else if (input == "/help") {
            cout << "\nAvailable commands:\n";
            cout << "  /msg <text>                       - Send message\n";
            cout << "  /getfile <filename>               - Download file from server\n";
            cout << "  /sendfile \"<source>\" <dest>      - Upload file to server\n";
            cout << "  /countspaces <filename>           - Count spaces in server file\n";
            cout << "  /exit                             - Disconnect\n\n";
            cout << "Example:\n";
            cout << "  /sendfile \"C:\\music\\song.mp3\" mysong.mp3\n\n";
        }
        else {
            cout << "Unknown command. Type /help\n";
        }
    }

    receiver.join();
    closesocket(sock);
    WSACleanup();
    return 0;
}