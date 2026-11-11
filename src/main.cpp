#include <iostream>
#include "db/Storage.h"

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   
    SetConsoleCP(CP_UTF8);         
#endif

    try {
        Storage db("postgresql://atm:atm@localhost:5432/atm");
        db.initSchema(ATM_SCHEMA_PATH);
        std::cout << "Таблицы созданы\n";
    } catch (const std::exception& e) {
        std::cout << "Ошибка: " << e.what() << "\n";
        return 1;
    }
}