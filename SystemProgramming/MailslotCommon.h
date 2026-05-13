#pragma once
#include <windows.h>
#include <string>
#include <iostream>

constexpr const char* SERVER_MAILSLOT_NAME = "\\\\.\\mailslot\\FileProcessorServer";
constexpr const char* CLIENT_MAILSLOT_NAME_PREFIX = "\\\\.\\mailslot\\ClientResponse_";

struct ClientRequest {
    DWORD processId;
    char filename[260];
    int maxReplacements;
};
