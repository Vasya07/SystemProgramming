#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <iostream>
#define BUFFER_SIZE 4096
#define MAX_PATH_LENGTH 256


int copy_file_c_library(const char* source, const char* destination);
int copy_file_windows_api(const char* source, const char* destination);
int copy_file_copyfile(const char* source, const char* destination);

int copy_file_c_library(const char* source, const char* destination) {
    FILE* src = NULL;
    FILE* dst = NULL;
    char buffer[BUFFER_SIZE];
    size_t bytes_read;

    if (fopen_s(&src, source, "rb") != 0 || src == NULL) {
        printf("Ошибка: не удалось открыть исходный файл '%s'\n", source);
        return 1;
    }

    if (fopen_s(&dst, destination, "wb") != 0 || dst == NULL) {
        printf("Ошибка: не удалось создать целевой файл '%s'\n", destination);
        fclose(src);
        return 2;
    }

    while ((bytes_read = fread(buffer, 1, BUFFER_SIZE, src)) > 0) {
        size_t bytes_written = fwrite(buffer, 1, bytes_read, dst);
        if (bytes_written != bytes_read) {
            printf("Ошибка записи в файл '%s'\n", destination);
            fclose(src);
            fclose(dst);
            return 3;
        }
    }

    if (ferror(src)) {
        printf("Ошибка чтения из файла '%s'\n", source);
        fclose(src);
        fclose(dst);
        return 4;
    }

    fclose(src);
    fclose(dst);

    printf("Копирование завершено успешно\n");
    return 0;
}

int copy_file_windows_api(const char* source, const char* destination) {
    HANDLE hSource = INVALID_HANDLE_VALUE;
    HANDLE hDestination = INVALID_HANDLE_VALUE;
    char buffer[BUFFER_SIZE];
    DWORD bytesRead = 0;
    DWORD bytesWritten = 0;
    BOOL readResult, writeResult;

    hSource = CreateFileA(
        source,
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hSource == INVALID_HANDLE_VALUE) {
        printf("Ошибка: не удалось открыть исходный файл '%s'. Код ошибки: %lu\n",
            source, GetLastError());
        return 1;
    }

    hDestination = CreateFileA(
        destination,
        GENERIC_WRITE,
        0,
        NULL,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hDestination == INVALID_HANDLE_VALUE) {
        printf("Ошибка: не удалось создать целевой файл '%s'. Код ошибки: %lu\n",
            destination, GetLastError());
        CloseHandle(hSource);
        return 2;
    }

    while (1) {
        readResult = ReadFile(hSource, buffer, BUFFER_SIZE, &bytesRead, NULL);

        if (!readResult || bytesRead == 0) {
            if (!readResult) {
                printf("Ошибка чтения из файла '%s'. Код ошибки: %lu\n",
                    source, GetLastError());
                CloseHandle(hSource);
                CloseHandle(hDestination);
                return 3;
            }
            break;
        }

        writeResult = WriteFile(hDestination, buffer, bytesRead, &bytesWritten, NULL);

        if (!writeResult || bytesWritten != bytesRead) {
            printf("Ошибка записи в файл '%s'. Код ошибки: %lu\n",
                destination, GetLastError());
            CloseHandle(hSource);
            CloseHandle(hDestination);
            return 4;
        }
    }

    CloseHandle(hSource);
    CloseHandle(hDestination);

    printf("Копирование завершено успешно\n");
    return 0;
}

int copy_file_copyfile(const char* source, const char* destination) {
    BOOL copyResult;
    copyResult = CopyFileA(
        source,
        destination,
        FALSE
    );

    if (!copyResult) {
        printf("Ошибка копирования файла. Код ошибки: %lu\n", GetLastError());
        return 1;
    }

    printf("Копирование завершено успешно (CopyFile)\n");
    return 0;
}


int main(int argc, char* argv[]) {
    char source[MAX_PATH_LENGTH];
    char destination[MAX_PATH_LENGTH];
    int choice;
    setlocale(LC_ALL, "Russian");


    if (argc == 4) {
        if (strncpy_s(source, MAX_PATH_LENGTH, argv[2], _TRUNCATE) != 0) {
            printf("Ошибка: слишком длинный путь к исходному файлу\n");
            return 1;
        }
        if (strncpy_s(destination, MAX_PATH_LENGTH, argv[3], _TRUNCATE) != 0) {
            printf("Ошибка: слишком длинный путь к целевому файлу\n");
            return 1;
        }
        choice = atoi(argv[1]);
    }
    else {
        printf("Введите путь к исходному файлу: ");
        if (fgets(source, MAX_PATH_LENGTH, stdin) == NULL) {
            printf("Ошибка ввода\n");
            return 1;
        }
        source[strcspn(source, "\n")] = '\0';

        printf("Введите путь к целевому файлу: ");
        if (fgets(destination, MAX_PATH_LENGTH, stdin) == NULL) {
            printf("Ошибка ввода\n");
            return 1;
        }
        destination[strcspn(destination, "\n")] = '\0';

        printf("\nВыберите способ копирования:\n");
        printf("1. Использовать библиотеку C\n");
        printf("2. Использовать Windows API\n");
        printf("3. Использовать функцию CopyFile\n");
        printf("Ваш выбор (1-3): ");

        if (scanf_s("%d", &choice) != 1) {
            printf("Ошибка ввода числа\n");
            return 1;
        }

        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
    }

    int result = 0;
    switch (choice) {
    case 1:
        result = copy_file_c_library(source, destination);
        break;
    case 2:
        result = copy_file_windows_api(source, destination);
        break;
    case 3:
        result = copy_file_copyfile(source, destination);
        break;
    default:
        printf("Неверный выбор. Допустимые значения: 1, 2, 3\n");
        result = 1;
        break;
    }

    if (result == 0) {
        printf("\nФайл успешно скопирован!\n");
    }
    else {
        printf("\nКопирование не удалось\n");
    }

    if (argc < 4) {
        printf("\nНажмите Enter для выхода...");
        getchar();
    }

    return result;
}
