#include <iostream>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <locale>

using namespace std;

int main(int argc, char* argv[]) {
    setlocale(LC_ALL, "Russian");

    if (argc < 3) {
        cerr << "Использование: " << argv[0] << " <входной_файл> <символ>" << endl;
        return 1;
    }

    const char* filename = argv[1];
    char targetChar = argv[2][0];

    FILE* file = nullptr;
    errno_t err = fopen_s(&file, filename, "rb");
    if (err != 0 || !file) {
        cerr << "Ошибка: Не удалось открыть файл " << filename << endl;
        return 1;
    }

    fseek(file, 0, SEEK_END);
    long fileSize = ftell(file);
    fseek(file, 0, SEEK_SET);

    if (fileSize < 0) {
        cerr << "Ошибка: Не удалось определить размер файла" << endl;
        fclose(file);
        return 1;
    }

    char* content = new char[fileSize + 1];
    size_t bytesRead = fread(content, 1, fileSize, file);
    content[bytesRead] = '\0';
    fclose(file);

    char* result = new char[fileSize * 2 + 1];
    int insertCount = 0;
    int resultIndex = 0;

    for (int i = 0; i < bytesRead; i++) {
        char c = content[i];
        result[resultIndex++] = c;

        if (c >= '0' && c <= '9') {
            result[resultIndex++] = ' ';
            insertCount++;
        }
    }
    result[resultIndex] = '\0';

    err = fopen_s(&file, filename, "wb");
    if (err != 0 || !file) {
        cerr << "Ошибка: Не удалось записать в файл " << filename << endl;
        delete[] content;
        delete[] result;
        return 1;
    }

    fwrite(result, 1, resultIndex, file);
    fclose(file);

    cout << "Количество вставленных пробелов: " << insertCount << endl;

    delete[] content;
    delete[] result;
    return 0;
}