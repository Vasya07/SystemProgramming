#include <windows.h>
#include <iostream>

using namespace std;
volatile int sum;

DWORD WINAPI Add(void* param)
{
    struct Data
    {
        int a;
        int b;
    };
    Data data = *(struct Data*)param;
    cout << "Поток запущен" << endl;
    sum = data.a + data.b;
    cout << "Поток завершен" << endl;
    return 0;
}

int main()
{
    setlocale(LC_ALL, "Russian");
    HANDLE hThread;
    DWORD IDThread;
    struct args
    {
        int a;
        int b;
    };
    args arg;
    cout << "Введите числа: " << endl;
    cin >> arg.a >> arg.b;

    // Запуск потока
    hThread = CreateThread(NULL, 0, Add, &arg, 0, &IDThread);
    if (hThread == NULL)
        return GetLastError();

    // Ожидание, пока поток закончит работу
    WaitForSingleObject(hThread, INFINITE);

    // Закрыть дескриптор потока
    CloseHandle(hThread);

    cout << "Сумма = " << sum << endl;
    return 0;
}