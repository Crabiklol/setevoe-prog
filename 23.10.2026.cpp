//1
#include <iostream>
#include <map>
#include <string>


using namespace std;

int main() {

    setlocale (LC_ALL, "Russian");

    map<string, double> menu = {
        {"espresso", 150.0},
        {"americano", 180.0},
        {"cappuccino", 220.0},
        {"latte", 250.0},
        {"croissant", 120.0},
        {"cheesecake", 280.0}
    };

    double total = 0.0;
    string item;

    cout << "=== Добро пожаловать в кофейню! ===" << endl;

    while (true) {
        cout << "\n--- Меню ---" << endl;
        for (auto& pair : menu) {
            cout << pair.first << " - " << pair.second << " руб." << endl;
        }
        cout << "--------------" << endl;

        cout << "Введите название напитка/блюда (или 'exit' для завершения): ";
        cin >> item;

        if (item == "exit") {
            break;
        }

        if (menu.find(item) != menu.end()) {
            total += menu[item];
            cout << "✓ " << item << " добавлен в заказ. Текущий итог: " << total << " руб." << endl;
        }
        else {
            cout << "✗ Такого пункта нет в меню. Попробуйте снова." << endl;
        }
    }

    cout << "\n=== Итоговый чек: " << total << " руб. ===" << endl;
    cout << "Спасибо за заказ!" << endl;

    return 0;
}
//2
#include <iostream>
#include <thread>
#include <chrono>

using namespace std;

int main() {
    setlocale(LC_ALL, "Russian");

    int beans = 100; // Начальное количество зерен (в граммах)
    int beansPerCup = 20; // Зерен на одну чашку
    string choice;

    cout << " Кофемашинка " << endl;
    cout << "Начальное количество зерен: " << beans << " г" << endl;

    while (beans >= beansPerCup) {
        cout << "\nОсталось зерен: " << beans << " г" << endl;
        cout << "Сварить кофе? (yes/no): ";
        cin >> choice;

        if (choice == "yes") {
            if (beans >= beansPerCup) {
                beans -= beansPerCup;
                cout << "Варим кофе..." << endl;

                // Имитация процесса варки (3 секунды)
                for (int i = 3; i > 0; i--) {
                    cout << i << "..." << endl;
                    this_thread::sleep_for(chrono::seconds(1));
                }

                cout << " Кофе готов! Наслаждайтесь!" << endl;
            }
        }
        else if (choice == "no") {
            cout << "Хорошо, можете включить машинку позже." << endl;
            break;
        }
        else {
            cout << "Пожалуйста, введите 'да' или 'нет'" << endl;
        }
    }

    if (beans < beansPerCup) {
        cout << "\n Зерна закончились! coffeemachine needs refill." << endl;
    }

    cout << "Кофемашинка выключена." << endl;

    return 0;
}
 
