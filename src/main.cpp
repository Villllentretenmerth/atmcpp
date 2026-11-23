#include <iostream>
#include "db/storage.h"
#include "hashing/PINtohash.h"
#include <limits>
#include <string>
#include "bank_rules/admin_service.h"
#include "bank_rules/auth_rules.h"
#include "bank_rules/bank_service.h"
#include "bank_rules/session.h"

#ifdef _WIN32
#include <windows.h>
#endif

std::string readline (const std::string& input){
    std::cout << input;
    std::string str;
    std::getline(std::cin, str);
    return str;
}

long long readll(const std::string& input){
    std::string str;
    size_t pos = 0;
    long long value;
    while(1){
        str = readline(input);
        try {
            pos = 0;
            value = std::stoll(str, &pos);
            if (pos == str.size()){
                return value;
            }
        }
        catch (...){
            std::cout << "Необходимо ввести целое число\n";
        }
    }
}

void printAccs(const std::vector<Account>& accounts){
    if (accounts.empty()){
        std::cout << "Нет счетов.\n";
        return;
    }

    for (const auto& acc: accounts){
        std::cout << "  Счет: №" << acc.get_id() << " | Баланс: " << acc.get_balance() << " валюты.\n";
    }
}

void MainMenuScreen(AuthRules& auth, bool& is_exec) {
    std::cout << "\n========== БАНКОМАТ ==========\n"
              << "1. Вставить карту\n"
              << "2. Вход администратора\n"
              << "0. Выход\n";

    long long choice = readll("Выберите действие: ");
    if (choice == 1) {
        std::string card = readline("Введите номер карты (16 цифр): ");
        InsCardRes res = auth.insertCard(card);
        if (res == InsCardRes::Not_found) {
            std::cout << "Карта не найдена.\n";
        } else if (res == InsCardRes::CardBlocked) {
            std::cout << "Карта заблокирована. Обратитесь к администратору.\n";
        }
    } else if (choice == 2) {
        std::string pass = readline("Пароль администратора: ");
        if (!auth.adminLogin(pass)) {
            std::cout << "Неверный пароль администратора.\n";
        }
    } else if (choice == 0) {
        is_exec = false;
    } else {
        std::cout << "Неизвестная команда.\n";
    }
}

void CardInsertedScreen(AuthRules& auth, const Session& session) {
    std::cout << "\n--- Карта " << session.user->maskedCard() << " ---\n";
    std::string pin = readline("Введите PIN-код (или 0 для возврата карты): ");
    if (pin == "0") {
        auth.ejectCard();
        std::cout << "Карта извлечена.\n";
        return;
    }

    PINCheck check = auth.enterPIN(pin);
    if (check.res == PinRes::Accepted) {
        std::cout << "Добро пожаловать, " << session.user->get_full_name() << "!\n";
    } else if (check.res == PinRes::WrongPIN) {
        std::cout << "Неверный PIN. Осталось попыток: " << check.attempts_left << "\n";
    } else if (check.res == PinRes::CardBlocked) {
        std::cout << "Превышено число попыток. Карта заблокирована\n";
    }
}

void UserMenuScreen(AuthRules& auth, BankService& bank, const Session& session) {
    std::cout << "\n=== Личный кабинет: " << session.user->get_full_name()
              << " (" << session.user->maskedCard() << ") ===\n"
              << "1. Мои счета и баланс\n"
              << "2. Пополнить счёт\n"
              << "3. Снять наличные\n"
              << "4. История операций\n"
              << "5. Сменить PIN-код\n"
              << "0. Забрать карту\n";

    long long choice = readll("Выберите действие: ");
    if (choice == 1) {
        printAccs(bank.myAccounts());
    } else if (choice == 2) {
        printAccs(bank.myAccounts());
        long long accId = readll("ID счёта: ");
        long long amount = readll("Сумма пополнения: ");
        MoneyResult res = bank.deposit(accId, amount);
        if (res == MoneyResult::Success) std::cout << "Счёт успешно пополнен.\n";
        else if (res == MoneyResult::InvalidAmount) std::cout << "Сумма должна быть больше 0 и кратна 5.\n";
        else std::cout << "Счёт не найден.\n";
    } else if (choice == 3) {
        printAccs(bank.myAccounts());
        long long accId = readll("ID счёта: ");
        long long amount = readll("Сумма снятия: ");
        MoneyResult res = bank.withdraw(accId, amount);
        if (res == MoneyResult::Success) std::cout << "Возьмите наличные.\n";
        else if (res == MoneyResult::InvalidAmount) std::cout << "Сумма должна быть больше 0 и кратна 5.\n";
        else if (res == MoneyResult::NotEnoughMoney) std::cout << "Недостаточно средств.\n";
        else std::cout << "Счёт не найден.\n";
    } else if (choice == 4) {
        printAccs(bank.myAccounts());
        long long accId = readll("ID счёта: ");
        auto hist = bank.history(accId, 20);
        if (!hist) {
            std::cout << "Счёт не найден.\n";
        } else if (hist->empty()) {
            std::cout << "Операций по этому счёту ещё нет.\n";
        } else {
            for (const auto& op : *hist) {
                std::cout << "  " << op.createdAt << " | " << display_type(op.type)
                          << " | " << op.amount << " валюты.\n";
            }
        }
    } else if (choice == 5) {
        std::string oldPin = readline("Старый PIN: ");
        std::string newPin = readline("Новый PIN (4 цифры): ");
        changePIN res = auth.changePinres(oldPin, newPin);
        if (res == changePIN::Accepted) std::cout << "PIN-код успешно изменён.\n";
        else if (res == changePIN::WrongOldPIN) std::cout << "Неверный старый PIN.\n";
        else std::cout << "Новый PIN должен состоять ровно из 4 цифр.\n";
    } else if (choice == 0) {
        auth.ejectCard();
        std::cout << "Не забудьте забрать карту!\n";
    } else {
        std::cout << "Неизвестная команда.\n";
    }
}

void AdminMenuScreen(AuthRules& auth, AdminService& admin) {
    std::cout << "\n=== Панель администратора ===\n"
              << "1. Список клиентов\n"
              << "2. Создать клиента\n"
              << "3. Открыть новый счёт клиенту\n"
              << "4. Посмотреть счета клиента\n"
              << "5. Разблокировать карту клиента\n"
              << "6. Сменить пароль администратора\n"
              << "0. Выйти из режима администратора\n";

    long long choice = readll("Выберите действие: ");
    if (choice == 1) {
        auto allUsers = admin.get_users();
        if (allUsers.empty()) {
            std::cout << "Клиентов нет.\n";
        } else {
            for (const auto& u : allUsers) {
                std::cout << "  ID: " << u.get_id() << " | " << u.get_full_name()
                          << " | " << u.get_card_number()
                          << (u.get_is_blocked() ? " [ЗАБЛОКИРОВАН]" : " [АКТИВЕН]") << "\n";
            }
        }
    } else if (choice == 2) {
        std::string name = readline("ФИО клиента: ");
        std::string card = readline("Номер карты (16 цифр): ");
        std::string pin = readline("PIN-код (4 цифры): ");
        CreateUserOutcome out = admin.createUser(name, card, pin);
        if (out.result == CreateUserResult::Success) {
            std::cout << "Клиент создан (ID: " << out.userId << "), открыт счёт №" << out.accountId << ".\n";
        } else if (out.result == CreateUserResult::InvalidName) {
            std::cout << "Ошибка: имя не может быть пустым.\n";
        } else if (out.result == CreateUserResult::InvalidCardNumber) {
            std::cout << "Ошибка: номер карты должен состоять из 16 цифр.\n";
        } else if (out.result == CreateUserResult::InvalidPin) {
            std::cout << "Ошибка: PIN должен состоять из 4 цифр.\n";
        } else if (out.result == CreateUserResult::CardAlreadyExists) {
            std::cout << "Ошибка: клиент с такой картой уже существует.\n";
        }
    } else if (choice == 3) {
        long long uid = readll("ID клиента: ");
        auto accId = admin.openAccount(uid);
        if (accId) std::cout << "Открыт новый счёт #" << *accId << ".\n";
        else std::cout << "Клиент не найден.\n";
    } else if (choice == 4) {
        long long uid = readll("ID клиента: ");
        printAccs(admin.accountsOf(uid));
    } else if (choice == 5) {
        long long uid = readll("ID клиента: ");
        if (admin.unblockUser(uid)) std::cout << "Карта клиента разблокирована.\n";
        else std::cout << "Клиент не найден.\n";
    } else if (choice == 6) {
        std::string pass = readline("Новый пароль (минимум 4 символа): ");
        if (admin.changeAdminPassword(pass)) std::cout << "Пароль администратора изменён.\n";
        else std::cout << "Ошибка: пароль слишком короткий.\n";
    } else if (choice == 0) {
        auth.adminLogout();
        std::cout << "Выход из режима администратора.\n";
    } else {
        std::cout << "Неизвестная команда.\n";
    }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    try {
        Storage db("postgresql://atm:atm@localhost:5432/atm");
        db.initSchema(ATM_SCHEMA_PATH);
        Pinhasher hasher;
        Session session;

        AuthRules auth(db, db, hasher, session);
        BankService bank(db, db, session);
        AdminService admin(db, db, db, hasher);

        if (auth.checkAdminPass("ifiwereyou")) {
            std::cout << "[Система] Задан пароль администратора по умолчанию: ifiwereyou\n";
        }

        bool is_exec = true;
        while (is_exec) {
            switch (session.fsm.get_state()) {
                case States::Main_menu:
                    MainMenuScreen(auth, is_exec);
                    break;
                case States::Card_inserted:
                    CardInsertedScreen(auth, session);
                    break;
                case States::Card_blocked:
                    auth.ejectCard();
                    std::cout << "Карта извлечена.\n";
                    break;
                case States::User_authentificated:
                    UserMenuScreen(auth, bank, session);
                    break;
                case States::Admin:
                    AdminMenuScreen(auth, admin);
                    break;
            }
        }
    } catch (const std::exception& e) {
        std::cout << "Критическая ошибка: " << e.what() << "\n";
        return 1;
    }
    return 0;
}