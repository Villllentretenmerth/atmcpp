#include <iostream>
#include "db/storage.h"
#include "hashing/PINtohash.h"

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
        Pinhasher hasher;

        if (!db.findUserbyCard("1111222233334444")) {
            long long id = db.createUser("1111222233334444", "Иван Петров", hasher.hash("1234"));
            std::cout << "Создан клиент id = " << id << "\n";
        }

        std::optional<User> user = db.findUserbyCard("1111222233334444");
        if (!user) {
            std::cout << "Клиент не найден\n";
            return 1;
        }

        std::cout << "PIN 1234: " << hasher.verify("1234", user->get_pin_in_hash()) << "\n";  
        std::cout << "PIN 0000: " << hasher.verify("0000", user->get_pin_in_hash()) << "\n";  

        user->register_fail_attempt();
        user->register_fail_attempt();
        user->register_fail_attempt();
        db.saveSecurityState(*user);

        std::optional<User> again = db.findUserbyId(user->get_id());
        std::cout << "Заблокирован после перечитывания: " << again->get_is_blocked() << "\n";
        long long uid = user->get_id();

        std::vector<Account> accounts = db.AccountOfUser(uid);
        long long acc_id;
        if (accounts.empty()) {
            acc_id = db.createAccount(uid);
            std::cout << "Открыт счёт id = " << acc_id << "\n";
        } else {
            acc_id = accounts[0].get_id();
        }

        long long before = db.findAccount(acc_id)->get_balance();
        std::cout << "Баланс до: " << before << "\n";

        db.deposit(acc_id, 5000);
        std::cout << "Снять 1000: " << db.withdraw(acc_id, 1000) << "\n";              // 1
        std::cout << "Снять слишком много: " << db.withdraw(acc_id, 999999999) << "\n"; // 0

        long long after = db.findAccount(acc_id)->get_balance();
        std::cout << "Баланс после: " << after
                  << (after - before == 4000 ? "  (верно, +4000)" : "  (ОШИБКА)") << "\n";

        std::cout << "Последние операции:\n";
        for (const Operation_log& op : db.history(acc_id, 5)) {
            std::cout << "  " << op.createdAt << "  " << display_type(op.type)
                      << "  " << op.amount << "\n";
        }

        if (!db.AdminPassHash()) {
            db.setAdminPass(hasher.hash("admin"));
            std::cout << "Задан пароль администратора по умолчанию\n";
        }
        std::string admin_hash = *db.AdminPassHash();
        std::cout << "[" << admin_hash << "] длина " << admin_hash.size() << "\n";
        std::cout << "Пароль admin: " << hasher.verify("admin", admin_hash) << "\n";  
        std::cout << "Пароль qwerty: " << hasher.verify("qwerty", admin_hash) << "\n";
    } catch (const std::exception& e) {
        std::cout << "Ошибка: " << e.what() << "\n";
        return 1;
    }
}