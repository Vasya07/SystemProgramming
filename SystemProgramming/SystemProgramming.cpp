#include <windows.h>
#include <iostream>
using namespace std;

volatile int n; // Переменная может измениться в любой момент

DWORD WINAPI Add(LPVOID iNum) {
	cout << "Поток запущен" << endl;
	n += (int)iNum;
	cout << "Поток остановлен" << endl;
	return 0;
}

int main() {
	setlocale(LC_ALL, "Russian");
	int inc = 523;
	HANDLE hThread;
	DWORD IDThread;

	cout << "n = " << n << endl;

	hThread = CreateThread(NULL, 0, Add, (void*)inc, 0, &IDThread);
	if (hThread == NULL) {
		return GetLastError();
	}

	WaitForSingleObject(hThread, INFINITE);
	CloseHandle(hThread);
	cout << "n = " << n << endl;
	return 0;
}