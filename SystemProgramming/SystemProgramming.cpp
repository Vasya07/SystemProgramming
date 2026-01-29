#include <iostream>
#include <string>
using namespace std;

int main() {
    setlocale(LC_ALL, "Russian");
    int count;
    cout << "Введите количество имен: ";
    cin >> count;
    cin.ignore();
    string* names = new string[count];

    cout << "Введите " << count << " имен:" << endl;
    for (int i = 0; i < count; i++) {
        cout << "Имя " << (i + 1) << ": ";
        getline(cin, names[i]);
    }

    string searchName;
    cout << "Введите имя для поиска: ";
    getline(cin, searchName);

    int foundIndex = -1;
    for (int i = 0; i < count; i++) {
        if (names[i] == searchName) {
            foundIndex = i;
            break;
        }
    }

    cout << "Индекс найденного имени: " << foundIndex << endl;
    delete[] names;

    return 0;
}
