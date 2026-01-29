// СОЗДАНИЕ ФАЙЛА (сперва это)

#include <windows.h>
#include <iostream>
#include <cstdio>
#include <cstring>

using namespace std;

struct Record {
    int id;
    char data[50];
};

int main() {
    HANDLE hFile;
    DWORD dwBytesWritten;

    hFile = CreateFile(
        TEXT("records.dat"),
        GENERIC_WRITE,
        0,
        NULL,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hFile == INVALID_HANDLE_VALUE) {
        cerr << "Ошибка создания файла." << endl;
        cerr << "Код ошибки: " << GetLastError() << endl;
        return 1;
    }

    Record record;
    int numRecords = 10;

    const char* types[] = { "Type A", "Type B", "Type C", "Type D" };

    for (int i = 0; i < numRecords; i++) {
        ZeroMemory(&record, sizeof(Record));
        record.id = i + 1;
        sprintf_s(record.data, sizeof(record.data),
            "Record %d - %s", i + 1, types[i % 4]);
        char temp[20];
        sprintf_s(temp, sizeof(temp), " (Value: %d)", (i + 1) * 10);
        strcat_s(record.data, sizeof(record.data), temp);

        if (!WriteFile(hFile, &record, sizeof(Record), &dwBytesWritten, NULL)) {
            cerr << "Ошибка записи в файл" << endl;
            CloseHandle(hFile);
            return 1;
        }

        cout << "Пишем запись " << i << ": ID=" << record.id
            << ", Data=" << record.data << endl;
    }

    CloseHandle(hFile);
    cout << "\nФайл успешно создан с " << numRecords << " записей" << endl;

    return 0;
}
// УСТАНОВКА УКАЗАТЕЛЕЙ (затем это)
// 
//#include <windows.h>
//#include <iostream>
//#include <cstdio>
//
//using namespace std;
//
//struct Record {
//    int id;
//    char data[50];
//};
//
//int main() {
//    HANDLE hFile;
//    DWORD dwBytesRead;
//    Record record;
//    long recordNumber;
//    LONG distanceLow = 0;
//    LONG* distanceHigh = NULL;
//    DWORD newPositionLow;
//    LONG newPositionHigh = 0;
//    DWORD dwErrorCode;
//    setlocale(LC_ALL, "Russian");
//
//    hFile = CreateFile(
//        TEXT("records.dat"),
//        GENERIC_READ,
//        0,
//        NULL,
//        OPEN_EXISTING,
//        FILE_ATTRIBUTE_NORMAL,
//        NULL
//    );
//
//    if (hFile == INVALID_HANDLE_VALUE) {
//        cerr << "Ошибка открытия файла" << endl;
//        cerr << "Код ошибки: " << GetLastError() << endl;
//        cout << "Нажмите любую клавишу для завершения...";
//        cin.get();
//        return 1;
//    }
//
//    DWORD fileSizeHigh;
//    DWORD fileSize = GetFileSize(hFile, &fileSizeHigh);
//    DWORD recordSize = sizeof(Record);
//    DWORD totalRecords = (fileSizeHigh * (MAXDWORD + 1) + fileSize) / recordSize;
//
//    cout << "Размер файла: " << fileSize << " байт" << endl;
//    cout << "Размер записи: " << recordSize << " байт" << endl;
//    cout << "Всего записей в файле: " << totalRecords << endl << endl;
//
//    cout << "Введите номер записи для чтения (от 0 до " << totalRecords - 1 << "): ";
//    cin >> recordNumber;
//
//    if (recordNumber < 0 || recordNumber >= totalRecords) {
//        cerr << "Неверный номер записи!" << endl;
//        CloseHandle(hFile);
//        cout << "Нажмите Enter для завершения...";
//        cin.get();
//        return 1;
//    }
//
//    LONGLONG offset = (LONGLONG)recordNumber * recordSize;
//    distanceLow = (LONG)offset;
//    distanceHigh = NULL;
//
//    newPositionLow = SetFilePointer(
//        hFile,
//        distanceLow,
//        distanceHigh,
//        FILE_BEGIN
//    );
//
//    if (newPositionLow == INVALID_SET_FILE_POINTER) {
//        dwErrorCode = GetLastError();
//        if (dwErrorCode != NO_ERROR) {
//            cerr << "Ошибка установки указателя файла." << endl;
//            cerr << "Код ошибки: " << dwErrorCode << endl;
//            CloseHandle(hFile);
//            cout << "Нажмите Enter для завершения...";
//            cin.get();
//            return 1;
//        }
//    }
//
//    cout << "Указатель установлен на позицию: " << newPositionLow << " байт" << endl;
//    cout << "Смещение до записи: " << offset << " байт" << endl;
//
//    if (!ReadFile(hFile, &record, recordSize, &dwBytesRead, NULL)) {
//        cerr << "Ошибка чтения записи." << endl;
//        cerr << "Код ошибки: " << GetLastError() << endl;
//        CloseHandle(hFile);
//        cout << "Нажмите Enter для завершения...";
//        cin.get();
//        return 1;
//    }
//
//    if (dwBytesRead != recordSize) {
//        cout << "Прочитано " << dwBytesRead << " байт вместо " << recordSize << endl;
//    }
//
//    cout << "Номер записи: " << recordNumber << endl;
//    cout << "ID (ключ): " << record.id << endl;
//    cout << "Данные: " << record.data << endl;
//    cout << endl;
//
//    distanceLow = recordSize;
//    newPositionLow = SetFilePointer(hFile, distanceLow, NULL, FILE_CURRENT);
//    cout << "После перемещения от текущей позиции на " << distanceLow << " байт: "
//        << newPositionLow << " байт" << endl;
//
//    distanceLow = -2 * recordSize;
//    newPositionLow = SetFilePointer(hFile, distanceLow, NULL, FILE_END);
//    cout << "После перемещения от конца файла на " << distanceLow << " байт: "
//        << newPositionLow << " байт" << endl;
//
//    CloseHandle(hFile);
//
//    cout << "\nОперация завершена успешно!" << endl;
//    cout << "Нажмите Enter для завершения...";
//    cin.ignore();
//    cin.get();
//
//    return 0;
//}