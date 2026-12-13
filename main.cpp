#include <iostream>
#include <limits>
#include <sstream>
#include <string>

#include "headers/CorrectnessTests.hpp"
#include "headers/Benchmarks/IndexBenchmarks.hpp"


/* Очистка консоли */
static void ClearScreen() {
    std::cout.flush(); 
    std::system("cls");
}

/* Сброс остатка ввода до конца строки */
static void ClearInputBuffer() {
    std::cin.clear(); 
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

/* Ожидание Enter */
static void WaitingForEnter() {
    std::cout << "Нажмите Enter для продолжения..."; 
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    ClearScreen();
}

int main() {
    ClearScreen();

    while(true) {
        std::cout << "BST-дерево и AVL-дерево\n";
        std::cout << "Главное меню:\n"
                  << "1) Тесты корректности (для всей программы)\n"
                  << "2) Тесты производительности (заглушка)\n"
                  << "0) Выход\n"
                  << "Выберите пункт: ";

        int main_choice;
        if(!(std::cin >> main_choice)) {
            if(std::cin.eof()) return 0;
            ClearInputBuffer();
            std::cout << "Неверный ввод.\n";
            WaitingForEnter();
            continue;
        }

        ClearInputBuffer();


        switch(main_choice) {
        case 1:
            ClearScreen();
            RunAllCorrectnessTests();
            WaitingForEnter();
            break;

        case 2:
            ClearScreen();
            std::cout << "Заглушечка.\n";
            WaitingForEnter();
            break;

        case 0:
            return 0;

        default:
            std::cout << "Неверный пункт меню.\n";
            WaitingForEnter();
            return 0;
        }
    }
}
