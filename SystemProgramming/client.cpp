#include "MailslotCommon.h"

HANDLE createClientMailslot(DWORD pid) {
    std::string slotName = std::string(CLIENT_MAILSLOT_NAME_PREFIX) + std::to_string(pid);
    HANDLE hSlot = CreateMailslotA(slotName.c_str(), 0, MAILSLOT_WAIT_FOREVER, NULL);
    if (hSlot == INVALID_HANDLE_VALUE) {
        std::cerr << "Client mailslot creation error: " << GetLastError() << std::endl;
    }
    return hSlot;
}

bool sendRequestToServer(const char* filename, int maxReplacements) {
    HANDLE hServer = CreateFileA(SERVER_MAILSLOT_NAME, GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (hServer == INVALID_HANDLE_VALUE) {
        std::cerr << "Server not running or mailslot not found" << std::endl;
        return false;
    }

    ClientRequest req;
    req.processId = GetCurrentProcessId();
    strncpy_s(req.filename, filename, sizeof(req.filename));
    req.maxReplacements = maxReplacements;

    DWORD bytesWritten;
    BOOL success = WriteFile(hServer, &req, sizeof(req), &bytesWritten, NULL);
    CloseHandle(hServer);
    return success == TRUE;
}

bool waitForResponse(int& operationCount, std::string& resultText) {
    HANDLE hClientSlot = createClientMailslot(GetCurrentProcessId());
    if (hClientSlot == INVALID_HANDLE_VALUE) return false;

    char buffer[65536];
    DWORD bytesRead;
    if (ReadFile(hClientSlot, buffer, sizeof(buffer) - 1, &bytesRead, NULL) && bytesRead > 0) {
        buffer[bytesRead] = '\0';
        std::string response(buffer);
        size_t newlinePos = response.find('\n');
        if (newlinePos != std::string::npos) {
            operationCount = std::stoi(response.substr(0, newlinePos));
            resultText = response.substr(newlinePos + 1);
        }
        CloseHandle(hClientSlot);
        return true;
    }

    CloseHandle(hClientSlot);
    return false;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: client.exe <input_filename> <max_replacements>" << std::endl;
        return -1;
    }

    const char* filename = argv[1];
    int maxReplacements = std::stoi(argv[2]);

    if (!sendRequestToServer(filename, maxReplacements)) {
        return -1;
    }

    std::cout << "Request sent, waiting for response..." << std::endl;

    int operationCount = 0;
    std::string result;
    if (waitForResponse(operationCount, result)) {
        std::cout << "Processing complete. Number of operations: " << operationCount << std::endl;
        std::cout << "Result saved to the file: output_" << filename << ".txt" << std::endl;
        return operationCount;
    }
    else {
        std::cerr << "Failed to get response from server" << std::endl;
        return -1;
    }
}
