#include "MailslotCommon.h"

HANDLE createServerMailslot() {
    HANDLE hMailslot = CreateMailslotA(
        SERVER_MAILSLOT_NAME,
        0,
        MAILSLOT_WAIT_FOREVER,
        NULL
    );
    if (hMailslot == INVALID_HANDLE_VALUE) {
        std::cerr << "Server mailslot creation error: " << GetLastError() << std::endl;
    }
    return hMailslot;
}

int processTextAndCount(const std::string& text, int maxReplacements, std::string& output) {
    output.clear();
    int replaced = 0;

    for (char ch : text) {
        bool isLetter = (ch >= 'A' && ch <= 'Z') ||
            (ch >= 'a' && ch <= 'z') ||
            (ch >= -64 && ch <= -1 && ch != -88 && ch != -72);

        if (isLetter && (maxReplacements == -1 || replaced < maxReplacements)) {
            output += std::to_string((unsigned char)ch);
            output += ' ';
            replaced++;
        }
        else {
            output += ch;
        }
    }
    return replaced;
}

bool sendResponseToClient(DWORD clientPid, const std::string& result, int operationCount) {
    std::string response = std::to_string(operationCount) + "\n" + result;
    std::string clientMailslotName = std::string(CLIENT_MAILSLOT_NAME_PREFIX) + std::to_string(clientPid);

    HANDLE hFile = CreateFileA(
        clientMailslotName.c_str(),
        GENERIC_WRITE,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        0,
        NULL
    );

    if (hFile == INVALID_HANDLE_VALUE) {
        std::cerr << "Failed to open client mailslot for PID " << clientPid << std::endl;
        return false;
    }

    DWORD bytesWritten;
    BOOL success = WriteFile(hFile, response.c_str(), (DWORD)response.size(), &bytesWritten, NULL);
    CloseHandle(hFile);
    return success == TRUE;
}

int main() {
    HANDLE hServerSlot = createServerMailslot();
    if (hServerSlot == INVALID_HANDLE_VALUE) return 1;

    std::cout << "Server started, waiting for clients to start..." << std::endl;

    while (true) {
        DWORD bytesRead;
        char buffer[4096];
        if (!ReadFile(hServerSlot, buffer, sizeof(buffer) - 1, &bytesRead, NULL) || bytesRead == 0) {
            continue;
        }
        buffer[bytesRead] = '\0';

        ClientRequest* request = reinterpret_cast<ClientRequest*>(buffer);
        std::cout << "Request received from process " << request->processId
            << ", file: " << request->filename
            << ", limit: " << request->maxReplacements << std::endl;

        HANDLE hIn = CreateFileA(request->filename, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
        if (hIn == INVALID_HANDLE_VALUE) {
            sendResponseToClient(request->processId, "Error while opening file", -1);
            continue;
        }

        DWORD fileSize = GetFileSize(hIn, NULL);
        char* fileContent = new char[fileSize + 1];
        ReadFile(hIn, fileContent, fileSize, &bytesRead, NULL);
        fileContent[fileSize] = '\0';
        CloseHandle(hIn);

        std::string outputText;
        int replaced = processTextAndCount(fileContent, request->maxReplacements, outputText);
        delete[] fileContent;

        std::string outFilename = "output_" + std::string(request->filename) + ".txt";
        HANDLE hOut = CreateFileA(outFilename.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
        if (hOut != INVALID_HANDLE_VALUE) {
            DWORD written;
            WriteFile(hOut, outputText.c_str(), (DWORD)outputText.size(), &written, NULL);
            CloseHandle(hOut);
        }

        sendResponseToClient(request->processId, outputText, replaced);
        std::cout << "Response sent. Replacements: " << replaced << std::endl;
    }

    CloseHandle(hServerSlot);
    return 0;
}
