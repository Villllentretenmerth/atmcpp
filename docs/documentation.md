# Документация проекта «Симулятор работы банкомата»

## 1. Общее описание

Проект **ATM C++** представляет собой консольное клиент-серверное приложение на языке C++, моделирующее работу банковского терминала (банкомата). Архитектура построена с разделением на независимые слои: модели, конечный автомат состояний, модуль криптографического хеширования, сервисы бизнес-логики, слой хранения данных (PostgreSQL) и консольный/визуальный интерфейс.

### Технологический стек
* **Язык:** C++20 `CMAKE_CXX_STANDARD 20`.
* **Система сборки:** CMake $\ge 3.16$.
* **СУБД и драйвер:** PostgreSQL, клиентская библиотека `libpqxx`.
* **Тестирование:** GoogleTest (`GTest::gtest`, `GTest::gtest_main`) + `CTest`.
* **Визуал:** `Qt 6.8.2`.

---

## 2. Архитектура и структура каталогов

Проект собирается в статическую библиотеку `atm_core`, к которой линкуются исполняемый файл приложения `atm\atm_gui` и тестовый бинарник `atm_tests`.

```text
atmcpp/
├── CMakeLists.txt
├── sql/
│   └── create_tables.sql          # Схема БД PostgreSQL
├── src/
│   ├── main.cpp                   # Консольный UI и цикл работы
│   ├── obj/                       # Доменные сущности
│   │   ├── user.h / user.cpp
│   │   ├── account.h
│   │   └── operation.h
│   ├── finstmach/                 # Конечный автомат (FSM)
│   │   └── atmstates.h / atmstates.cpp
│   ├── hashing/                   # Криптография
│   │   ├── SHA256.h / SHA256.cpp
│   │   └── PINtohash.h / PINtohash.cpp
│   ├── bank_rules/                # Интерфейсы и сервисы бизнес-логики
│   │   ├── bank_rules.h           # Абстрактные интерфейсы репозиториев
│   │   ├── session.h              # Текущая сессия банкомата
│   │   ├── auth_rules.h / auth_rules.cpp
│   │   ├── bank_service.h / bank_service.cpp
│   │   └── admin_service.h / admin_service.cpp
│   └── db/                        # Слой работы с БД
│   |   └── storage.h / storage.cpp
|   └── gui/
|       |── atm_window.h / atm_window.cpp
|       └── main_gui.cpp
└── tests/                         # Модульные тесты
    ├── user_test.cpp
    ├── fsm_test.cpp
    ├── hashing_test.cpp
    └── bank_service_test.cpp
```

### Принцип инверсии зависимостей
Сервисы бизнес-логики (`AuthRules`, `BankService`, `AdminService`) не зависят напрямую от `libpqxx` и класса `Storage`. Вместо этого они принимают ссылки на абстрактные интерфейсы из `bank_rules.h`:
* `IUserRules` — операции с пользователями;
* `IAccountRules` — операции со счетами и балансом;
* `IOperationRules` — получение истории транзакций;
* `IAdminRules` — чтение и запись хеша пароля администратора;
* `IPinHasher` — абстракция алгоритма хеширования.

Класс `Storage` реализует все четыре репозиторных интерфейса через наследование, а в модульных тестах их подменяют лёгкие фейковые реализации (`FakeAccountRules`, `FakeOperationRules`).

---

## 3. Схема базы данных (`sql/create_tables.sql`)

Используются четыре реляционные таблицы:

| Таблица | Поля | Ограничения и назначение |
|---|---|---|
| `users` | `id`, `full_name`, `card_number`, `pin_hash`, `failed_attempts`, `is_blocked` | `id` — PK (identity); `card_number` — `char(16)` UNIQUE; хранит состояние безопасности карты. |
| `accounts` | `id`, `uid`, `balance` | `uid` — FK на `users(id)`; `balance >= 0` (`CHECK`), по умолчанию `0`. |
| `operations` | `id`, `acc_id`, `type`, `amount`, `created_at` | `acc_id` — FK на `accounts(id)`; `type IN ('deposit', 'withdraw')`; `amount >= 0`; метка времени `timestamptz DEFAULT now()`. |
| `admin` | `id`, `password_hash` | Единственная запись (`id = 1` через `CHECK`), хранит хеш пароля администратора. |

---

## 4. Описание модулей

### 4.1. Сущности (`src/obj/`)
* **`User`** (`user.h`, `user.cpp`):
  * Хранит `id`, `full_name`, `card_number`, `pin_in_hash`, `cnt_failed_attempts`, `is_blocked`.
  * Константа `num_of_max_fail_attemps = 3`.
  * Методы: `register_fail_attempt()` (инкрементирует счётчик и блокирует при достижении лимита), `reset_failed_attempts()`, `unblock()`, `maskedCard()` (формат `**** **** **** XXXX`), статические валидаторы `isValidCardNumber()` (ровно 16 цифр) и `isValidPin()` (ровно 4 цифры).
* **`Account`** (`account.h`):
  * Хранит `id`, `uid`, `balance`.
  * Метод `can_withdraw(amount)` проверяет `amount > 0 && amount <= balance`.
* **`Operation_log` и `OperationType`** (`operation.h`):
  * Перечисление `OperationType::Withdraw`, `OperationType::Deposit`.
  * Вспомогательные функции `to_db_str()`, `operationTypeFromDb()`, `display_type()`.

### 4.2. Конечный автомат (`src/finstmach/`)
Класс `Atmstmach` реализует детерминированный конечный автомат на основе статической таблицы переходов `std::map<std::pair<States, Events>, States>`.

**Состояния (`States`):** `Main_menu`, `Card_inserted`, `User_authentificated`, `Card_blocked`, `Admin`.

**Таблица допустимых переходов:**

| Исходное состояние | Событие (`Events`) | Целевое состояние |
|---|---|---|
| `Main_menu` | `Insert_card` | `Card_inserted` |
| `Main_menu` | `Admin_login` | `Admin` |
| `Card_inserted` | `PIN_correct` | `User_authentificated` |
| `Card_inserted` | `PIN_incorrect` | `Card_inserted` |
| `Card_inserted` | `Attempts_over` | `Card_blocked` |
| `Card_inserted` | `Eject_card` | `Main_menu` |
| `Card_blocked` | `Eject_card` | `Main_menu` |
| `User_authentificated` | `Eject_card` | `Main_menu` |
| `Admin` | `Admin_logout` | `Main_menu` |

Попытка выполнить недопустимый переход через `converse()` выбрасывает `std::logic_error`.

### 4.3. Криптография и хеширование (`src/hashing/`)
* **`sha256()`** (`SHA256.cpp`): реализация стандарта SHA-256.
* **`Pinhasher`** (`PINtohash.h`, `PINtohash.cpp`):
  * Генерирует 16-байтную случайную соль (`std::random_device`) в hex-представлении (32 символа).
  * Выполняет итеративное хеширование: $H_1 = \text{SHA256}(\text{salt} \parallel \text{pin})$, $H_k = \text{SHA256}(H_{k-1})$ для $k = 2 \dots N$ (по умолчанию $N = 10000$).
  * Формат хранения: `sha256|<iterations>|<salt_hex>|<hash_hex>`.
  * Метод `verify()` проверяет формат, диапазон итераций ($1 \le N \le 10^7$) и выполняет побайтовое сравнение через XOR за постоянное время (защита от атак по времени).

### 4.4. Сервисы бизнес-логики (`src/bank_rules/`)
* **`Session`** (`session.h`): объединяет экземпляр `Atmstmach` и `std::optional<User>`. Метод `isAuth()` возвращает `true` только при состоянии `User_authentificated` и наличии пользователя.
* **`AuthRules`** (`auth_rules.h`, `auth_rules.cpp`):
  * `insertCard()` — ищет карту, проверяет блокировку, переводит FSM в `Card_inserted`.
  * `enterPIN()` — сверяет PIN, сбрасывает счётчик ошибок при успехе, либо увеличивает счётчик и при достижении лимита блокирует карту.
  * `changePinres()` — проверяет авторизацию, старый PIN и формат нового PIN, обновляет хеш в БД и сессии.
  * `adminLogin()`, `adminLogout()`, `checkAdminPass()` — аутентификация администратора и первичная инициализация пароля.
* **`BankService`** (`bank_service.h`, `bank_service.cpp`):
  * Константа `MIN_BANKNOTE = 5`.
  * `myAccounts()` — список счетов текущего авторизованного пользователя.
  * `deposit()` / `withdraw()` — проверка кратности `MIN_BANKNOTE`, проверка принадлежности счёта текущему пользователю (`ownAccount()`), проверка баланса при снятии.
  * `history()` — получение последних `limit` (по умолчанию 20) операций по своему счёту.
* **`AdminService`** (`admin_service.h`, `admin_service.cpp`):
  * `createUser()` — валидация ФИО, номера карты, PIN и уникальности карты; создание пользователя и автоматическое открытие первого счёта.
  * `openAccount()`, `get_users()`, `accountsOf()`, `unblockUser()`, `changeAdminPassword()` (минимум 4 символа).

### 4.5. Слой БД (`src/db/storage.h`, `storage.cpp`)
* Использует параметризованные SQL-запросы (`pqxx::params`) для защиты от SQL-инъекций.
* Читающие запросы выполняются в `pqxx::read_transaction`, изменяющие — в `pqxx::work` с явным `tx.commit()`.
* Операции `deposit` и `withdraw` атомарно обновляют баланс и добавляют запись в `operations` в рамках одной транзакции. При снятии используется условие `WHERE id = $2 AND balance >= $1` для защиты от гонок и ухода в отрицательный баланс.

### 4.6. Консольный интерфейс (`src/main.cpp`)
* На Windows включает кодировку UTF-8 в консоли (`SetConsoleOutputCP(CP_UTF8)`).
* В бесконечном цикле диспетчеризует экраны в зависимости от состояния `session.fsm.get_state()`: `MainMenuScreen`, `CardInsertedScreen`, `UserMenuScreen`, `AdminMenuScreen` и автоматическое извлечение карты в `Card_blocked`.
* Безопасный ввод целых чисел реализован через `readll()` с проверкой полного разбора строки `std::stoll`.

### 4.7. Графический интерфейс (`src/gui/main_gui.cpp`, `atm_window.h`, `atm_window.cpp`)
* Собирается как отдельная цель `atm_gui` поверх статической библиотеки `atm_core` (управляется опцией CMake `BUILD_GUI`, поддерживает Qt6 и Qt5).
* **Точка входа (`main_gui.cpp`)**:
  * Инициализирует `QApplication`, применяет классическую светлую палитру в стиле `Fusion` (`applyClassicLightPalette()`).
  * Подключается к PostgreSQL (поддерживает переменную окружения `ATM_DB_URL`), инициализирует схему БД, пароль администратора по умолчанию и запускает главное окно `AtmWindow`.
* **Главное окно (`AtmWindow`)**:
  * Построено на базе `QStackedWidget` и синхронизирует отображаемый экран с состоянием конечного автомата `session.fsm.get_state()` через метод `syncWithFsm()`.
  * **Главное меню (`Main_menu`)** – ввод 16-значного номера карты с валидатором (`QRegularExpressionValidator`) и кнопка входа администратора.
  * **Ввод PIN-кода (`Card_inserted` / `Card_blocked`)** – маскированное поле ввода, отображение оставшихся попыток и автоматическое извлечение карты при блокировке.
  * **Личный кабинет (`User_authentificated`)** – таблица счетов клиента и панель истории последних 20 операций (`QSplitter`), операции пополнения/снятия с шагом кратности `5`, смена PIN-кода.
  * **Панель администратора (`Admin`)** – таблица всех клиентов со статусом (`АКТИВЕН` / `ЗАБЛОКИРОВАН`), создание клиента, открытие нового счёта, просмотр счетов клиента, разблокировка карты и смена пароля администратора.

---
