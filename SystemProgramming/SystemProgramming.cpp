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

    // запуск потока
    hThread = CreateThread(NULL, 0, Add, &arg, 0, &IDThread);
    if (hThread == NULL)
        return GetLastError();

    // ожидание, пока поток закончит работу
    WaitForSingleObject(hThread, INFINITE);

    // закрыть дескриптор потока
    CloseHandle(hThread);

    cout << "Сумма = " << sum << endl;
    return 0;
}