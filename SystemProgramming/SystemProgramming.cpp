#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <iostream>

#define MAX_NUMBER_LENGTH 32

using namespace std;

void CreateTestFile(const char* filename) {
    HANDLE hFile = CreateFileA(
        filename,
        GENERIC_WRITE,
        0,
        NULL,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hFile == INVALID_HANDLE_VALUE) {
        cout << "Ошибка создания файла: " << GetLastError() << endl;
        return;
    }

    const char* content = "42 15 73 28 91 36 57 84 69 10\n"
        "105 23 67 89 14 45 78 92 31 56";

    DWORD bytesWritten;
    WriteFile(hFile, content, strlen(content), &bytesWritten, NULL);

    CloseHandle(hFile);
    cout << "Файл " << filename << " успешно создан" << endl;
}

int FindMaxNumber(const char* buffer, DWORD size) {
    int maxNum = -2147483648;
    char number[MAX_NUMBER_LENGTH];
    int numPos = 0;
    int currentNum = 0;
    int isNegative = 0;
    int isNumber = 0;

    for (DWORD i = 0; i < size; i++) {
        char c = buffer[i];

        if (c >= '0' && c <= '9') {
            if (!isNumber) {
                isNumber = 1;
                numPos = 0;
                isNegative = 0;
            }
            number[numPos++] = c;
        }
        else if (c == '-' && !isNumber) {
            isNegative = 1;
            isNumber = 1;
            numPos = 0;
        }
        else if (isNumber) {
            number[numPos] = '\0';

            currentNum = 0;
            for (int j = 0; j < numPos; j++) {
                currentNum = currentNum * 10 + (number[j] - '0');
            }
            if (isNegative) {
                currentNum = -currentNum;
            }
            if (currentNum > maxNum) {
                maxNum = currentNum;
            }

            isNumber = 0;
        }
    }

    if (isNumber) {
        number[numPos] = '\0';
        currentNum = 0;
        for (int j = 0; j < numPos; j++) {
            currentNum = currentNum * 10 + (number[j] - '0');
        }
        if (isNegative) {
            currentNum = -currentNum;
        }
        if (currentNum > maxNum) {
            maxNum = currentNum;
        }
    }

    return maxNum;
}

void IntToStr(int num, char* buffer) {
    int isNegative = 0;
    int pos = 0;

    if (num < 0) {
        isNegative = 1;
        num = -num;
    }

    char temp[MAX_NUMBER_LENGTH];
    int tempPos = 0;

    if (num == 0) {
        temp[tempPos++] = '0';
    }
    else {
        while (num > 0) {
            temp[tempPos++] = '0' + (num % 10);
            num /= 10;
        }
    }

    if (isNegative) {
        buffer[pos++] = '-';
    }

    for (int i = tempPos - 1; i >= 0; i--) {
        buffer[pos++] = temp[i];
    }

    buffer[pos] = '\0';
}

int main() {
    setlocale(LC_ALL, "Russian");
    char filename[] = "FCP.txt";
    HANDLE hFile = NULL;
    HANDLE hMapping = NULL;
    LPVOID pMappedFile = NULL;
    DWORD fileSize;

    CreateTestFile(filename);

    hFile = CreateFileA(
        filename,
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hFile == INVALID_HANDLE_VALUE) {
        cout << "Ошибка открытия файла: " << GetLastError() << endl;
        return 1;
    }

    fileSize = GetFileSize(hFile, NULL);
    if (fileSize == INVALID_FILE_SIZE) {
        cout << "Ошибка получения размера файла" << endl;
        CloseHandle(hFile);
        return 1;
    }

    hMapping = CreateFileMapping(
        hFile,
        NULL,
        PAGE_READWRITE,
        0,
        0,
        NULL
    );

    if (hMapping == NULL) {
        cout << "Ошибка создания отображения файла: " << GetLastError() << endl;
        CloseHandle(hFile);
        return 1;
    }

    pMappedFile = MapViewOfFile(
        hMapping,
        FILE_MAP_ALL_ACCESS,
        0,
        0,
        0
    );

    if (pMappedFile == NULL) {
        cout << "Ошибка отображения файла в память: " << GetLastError() << endl;
        CloseHandle(hMapping);
        CloseHandle(hFile);
        return 1;
    }
    cout << endl;
    cout << "Содержимое файла:" << endl;
    char* fileContent = (char*)pMappedFile;
    for (DWORD i = 0; i < fileSize; i++) {
        cout << fileContent[i];
    }
    cout << endl;

    int maxNumber = FindMaxNumber((const char*)pMappedFile, fileSize);
    cout << "Максимальное число в файле: " << maxNumber << endl;

    char* originalContent = (char*)HeapAlloc(GetProcessHeap(), 0, fileSize + 1);
    if (originalContent == NULL) {
        cout << "Ошибка выделения памяти" << endl;
        UnmapViewOfFile(pMappedFile);
        CloseHandle(hMapping);
        CloseHandle(hFile);
        return 1;
    }

    memcpy(originalContent, pMappedFile, fileSize);
    originalContent[fileSize] = '\0';

    cout << "Записываем информацию о максимальном числе в файл" << endl;
    UnmapViewOfFile(pMappedFile);
    CloseHandle(hMapping);
    SetFilePointer(hFile, 0, NULL, FILE_BEGIN);
    SetEndOfFile(hFile);
    char maxNumStr[MAX_NUMBER_LENGTH];
    IntToStr(maxNumber, maxNumStr);
    const char* appendStr = "\n\nМаксимальное число: ";
    DWORD appendStrLen = strlen(appendStr);
    DWORD maxNumStrLen = strlen(maxNumStr);
    DWORD newFileSize = fileSize + appendStrLen + maxNumStrLen;

    char* newContent = (char*)HeapAlloc(GetProcessHeap(), 0, newFileSize);
    if (newContent == NULL) {
        cout << "Ошибка выделения памяти" << endl;
        HeapFree(GetProcessHeap(), 0, originalContent);
        CloseHandle(hFile);
        return 1;
    }
    memcpy(newContent, originalContent, fileSize);
    char* pos = newContent + fileSize;
    memcpy(pos, appendStr, appendStrLen);
    pos += appendStrLen;
    memcpy(pos, maxNumStr, maxNumStrLen);
    HeapFree(GetProcessHeap(), 0, originalContent);
    DWORD bytesWritten;
    BOOL writeResult = WriteFile(hFile, newContent, newFileSize, &bytesWritten, NULL);

    if (!writeResult || bytesWritten != newFileSize) {
        cout << "Ошибка при записи в файл: " << GetLastError() << endl;
    }
    else {
        cout << "Информация успешно записана в файл" << endl;
    }

    HeapFree(GetProcessHeap(), 0, newContent);
    CloseHandle(hFile);
    hFile = CreateFileA(
        filename,
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hFile != INVALID_HANDLE_VALUE) {
        fileSize = GetFileSize(hFile, NULL);

        hMapping = CreateFileMapping(
            hFile,
            NULL,
            PAGE_READONLY,
            0,
            0,
            NULL
        );

        if (hMapping != NULL) {
            pMappedFile = MapViewOfFile(
                hMapping,
                FILE_MAP_READ,
                0,
                0,
                0
            );

            if (pMappedFile != NULL) {
                cout << endl;
                cout << "Обновленное содержимое файла:" << endl;
                char* updatedContent = (char*)pMappedFile;
                for (DWORD i = 0; i < fileSize; i++) {
                    cout << updatedContent[i];
                }
                cout << endl;

                UnmapViewOfFile(pMappedFile);
            }
            CloseHandle(hMapping);
        }
        CloseHandle(hFile);
    }
    return 0;
}