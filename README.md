# Симулятор работы банкомата (ATM C++)
# 25944 Сизиков Евгений Владиславович

Консольный симулятор банкомата на языке **C++20** с хранением данных в **PostgreSQL**, конечным автоматом состояний (FSM), хешированием PIN-кодов (SHA-256 с солью) и набором модульных тестов на **GoogleTest**.

## Основные возможности

* **Режим клиента:** вставка карты, авторизация по PIN-коду (блокировка после 3 неудачных попыток), просмотр счетов и балансов, пополнение и снятие наличных (суммы кратны 5), просмотр истории операций, смена PIN-кода.
* **Режим администратора:** просмотр списка клиентов, создание клиента (автоматически открывается первый счёт), открытие дополнительных счетов, просмотр счетов клиента, разблокировка карты, смена пароля администратора.
* **Безопасность:** хранение PIN-кодов и пароля администратора в виде итеративного SHA-256 с 16-байтной случайной солью и проверкой за постоянное время.

## Настройка базы данных

Создайте пользователя и базу данных в PostgreSQL (параметры по умолчанию заданы в `src/main.cpp`):

```sql
CREATE USER atm WITH PASSWORD 'atm';
CREATE DATABASE atm OWNER atm;
```

Таблицы создаются автоматически при первом запуске программы из файла `sql/create_tables.sql`.

## Сборка и запуск

### Linux (Ubuntu / Debian)

```bash
sudo apt update
sudo apt install -y build-essential cmake libpqxx-dev libgtest-dev postgresql qtbase

cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### macOS (Homebrew)

```bash
brew install cmake libpqxx googletest postgresql@16 qtbase

cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### Windows (MSVC + vcpkg)

```powershell
vcpkg install libpqxx gtest qtbase

cmake -B build -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
```

## Запуск приложения и тестов

```bash
# Запуск банкомата
./build/atm            # Linux / macOS
./build/atm_gui         # gui-версия
.\build\Release\atm.exe  # Windows
.\build\Release\atm_gui.exe # gui-версия

# Запуск модульных тестов
ctest --test-dir build --output-on-failure
```

При первом запуске автоматически устанавливается пароль администратора по умолчанию: `ifiwereyou`.

## Структура проекта

* `sql/` — SQL-скрипт инициализации таблиц БД.
* `src/obj/` — доменные сущности (`User`, `Account`, `Operation_log`).
* `src/finstmach/` — конечный автомат состояний банкомата (`Atmstmach`).
* `src/hashing/` — реализация SHA-256 и хеширования PIN-кодов (`Pinhasher`).
* `src/db/` — слой доступа к PostgreSQL (`Storage`).
* `src/bank_rules/` — интерфейсы и сервисы бизнес-логики (`AuthRules`, `BankService`, `AdminService`, `Session`).
* `src/gui/` — визуальная часть, созданная с помощью Qt.
* `src/main.cpp` — консольный интерфейс и точка входа.
* `tests/` — модульные тесты GoogleTest.