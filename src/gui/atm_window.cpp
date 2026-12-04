#include "gui/atm_window.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QMessageBox>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSplitter>
#include <QVBoxLayout>
#include <stdexcept>

namespace {
constexpr int PAGE_MAIN_MENU = 0;
constexpr int PAGE_PIN = 1;
constexpr int PAGE_USER = 2;
constexpr int PAGE_ADMIN = 3;
}  // namespace

AtmWindow::AtmWindow(AuthRules& auth, BankService& bank, AdminService& admin,
                     Session& session, QWidget* parent)
    : QMainWindow(parent), auth(auth), bank(bank), admin(admin), session(session) {
    setWindowTitle("Банкомат (ATM Simulator)");
    resize(860, 560);
    setMinimumSize(740, 480);

    setupStyle();

    stack = new QStackedWidget(this);
    stack->addWidget(createMainMenuPage());
    stack->addWidget(createPinPage());
    stack->addWidget(createUserPage());
    stack->addWidget(createAdminPage());
    setCentralWidget(stack);

    syncWithFsm();
}

void AtmWindow::setupStyle() {
}

QWidget* AtmWindow::createMainMenuPage() {
    auto* page = new QWidget(this);
    auto* outer = new QVBoxLayout(page);
    outer->setAlignment(Qt::AlignCenter);

    auto* panel = new QWidget(page);
    panel->setObjectName("CardPanel");
    panel->setFixedWidth(400);

    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(12);

    auto* title = new QLabel("БАНКОМАТ", panel);
    title->setObjectName("TitleLabel");
    title->setAlignment(Qt::AlignCenter);

    auto* subtitle = new QLabel("Введите номер карты (16 цифр):", panel);
    subtitle->setObjectName("SubtitleLabel");
    subtitle->setAlignment(Qt::AlignCenter);

    cardEdit = new QLineEdit(panel);
    cardEdit->setPlaceholderText("4111111111111111");
    cardEdit->setMaxLength(16);
    cardEdit->setValidator(new QRegularExpressionValidator(QRegularExpression("\\d{0,16}"), cardEdit));

    auto* insertBtn = new QPushButton("Вставить карту", panel);
    auto* adminBtn = new QPushButton("Вход администратора", panel);

    connect(insertBtn, &QPushButton::clicked, this, &AtmWindow::onInsertCard);
    connect(cardEdit, &QLineEdit::returnPressed, this, &AtmWindow::onInsertCard);
    connect(adminBtn, &QPushButton::clicked, this, &AtmWindow::onAdminLogin);

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addWidget(cardEdit);
    layout->addWidget(insertBtn);
    layout->addSpacing(6);
    layout->addWidget(adminBtn);

    outer->addWidget(panel);
    return page;
}

QWidget* AtmWindow::createPinPage() {
    auto* page = new QWidget(this);
    auto* outer = new QVBoxLayout(page);
    outer->setAlignment(Qt::AlignCenter);

    auto* panel = new QWidget(page);
    panel->setObjectName("CardPanel");
    panel->setFixedWidth(360);

    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(22, 22, 22, 22);
    layout->setSpacing(10);

    auto* title = new QLabel("Ввод PIN-кода", panel);
    title->setObjectName("TitleLabel");
    title->setAlignment(Qt::AlignCenter);

    pinCardLabel = new QLabel(panel);
    pinCardLabel->setObjectName("SubtitleLabel");
    pinCardLabel->setAlignment(Qt::AlignCenter);

    pinEdit = new QLineEdit(panel);
    pinEdit->setEchoMode(QLineEdit::Password);
    pinEdit->setAlignment(Qt::AlignCenter);
    pinEdit->setPlaceholderText("****");
    pinEdit->setMaxLength(4);
    pinEdit->setValidator(new QRegularExpressionValidator(QRegularExpression("\\d{0,4}"), pinEdit));

    pinStatusLabel = new QLabel(panel);
    pinStatusLabel->setObjectName("ErrorLabel");
    pinStatusLabel->setAlignment(Qt::AlignCenter);

    auto* keypad = new QGridLayout();
    keypad->setSpacing(6);
    for (int d = 1; d <= 9; ++d) {
        auto* btn = new QPushButton(QString::number(d), panel);
        btn->setObjectName("KeypadBtn");
        connect(btn, &QPushButton::clicked, this, [this, d]() {
            if (pinEdit->text().size() < 4) {
                pinEdit->setText(pinEdit->text() + QString::number(d));
            }
        });
        keypad->addWidget(btn, (d - 1) / 3, (d - 1) % 3);
    }

    auto* clearBtn = new QPushButton("C", panel);
    clearBtn->setObjectName("KeypadBtn");
    connect(clearBtn, &QPushButton::clicked, pinEdit, &QLineEdit::clear);

    auto* zeroBtn = new QPushButton("0", panel);
    zeroBtn->setObjectName("KeypadBtn");
    connect(zeroBtn, &QPushButton::clicked, this, [this]() {
        if (pinEdit->text().size() < 4) {
            pinEdit->setText(pinEdit->text() + "0");
        }
    });

    auto* backBtn = new QPushButton("<-", panel);
    backBtn->setObjectName("KeypadBtn");
    connect(backBtn, &QPushButton::clicked, this, [this]() {
        QString t = pinEdit->text();
        if (!t.isEmpty()) {
            t.chop(1);
            pinEdit->setText(t);
        }
    });

    keypad->addWidget(clearBtn, 3, 0);
    keypad->addWidget(zeroBtn, 3, 1);
    keypad->addWidget(backBtn, 3, 2);

    auto* btnRow = new QHBoxLayout();
    auto* ejectBtn = new QPushButton("Вернуть карту", panel);
    auto* okBtn = new QPushButton("Войти", panel);
    btnRow->addWidget(ejectBtn);
    btnRow->addWidget(okBtn);

    connect(okBtn, &QPushButton::clicked, this, &AtmWindow::onSubmitPin);
    connect(pinEdit, &QLineEdit::returnPressed, this, &AtmWindow::onSubmitPin);
    connect(ejectBtn, &QPushButton::clicked, this, &AtmWindow::onEjectCard);

    layout->addWidget(title);
    layout->addWidget(pinCardLabel);
    layout->addWidget(pinEdit);
    layout->addWidget(pinStatusLabel);
    layout->addLayout(keypad);
    layout->addLayout(btnRow);

    outer->addWidget(panel);
    return page;
}

QWidget* AtmWindow::createUserPage() {
    auto* page = new QWidget(this);
    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(14, 14, 14, 14);
    root->setSpacing(10);

    auto* topBar = new QHBoxLayout();
    userHeaderLabel = new QLabel(page);
    userHeaderLabel->setObjectName("TitleLabel");
    auto* changePinBtn = new QPushButton("Сменить PIN", page);
    auto* ejectBtn = new QPushButton("Забрать карту", page);

    topBar->addWidget(userHeaderLabel, 1);
    topBar->addWidget(changePinBtn);
    topBar->addWidget(ejectBtn);

    auto* actionsRow = new QHBoxLayout();
    auto* depositBtn = new QPushButton("Пополнить счёт", page);
    auto* withdrawBtn = new QPushButton("Снять наличные", page);
    auto* refreshBtn = new QPushButton("Обновить", page);

    actionsRow->addWidget(depositBtn);
    actionsRow->addWidget(withdrawBtn);
    actionsRow->addStretch();
    actionsRow->addWidget(refreshBtn);

    auto* splitter = new QSplitter(Qt::Horizontal, page);

    auto* leftBox = new QWidget(splitter);
    auto* leftLayout = new QVBoxLayout(leftBox);
    leftLayout->setContentsMargins(0, 0, 4, 0);
    auto* accLabel = new QLabel("Мои счета:", leftBox);
    accLabel->setObjectName("SubtitleLabel");
    accountsTable = new QTableWidget(0, 2, leftBox);
    accountsTable->setHorizontalHeaderLabels({"Счёт №", "Баланс (валюты)"});
    accountsTable->verticalHeader()->setVisible(false);
    accountsTable->horizontalHeader()->setStretchLastSection(true);
    accountsTable->setAlternatingRowColors(true);
    accountsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    accountsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    accountsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    leftLayout->addWidget(accLabel);
    leftLayout->addWidget(accountsTable);

    auto* rightBox = new QWidget(splitter);
    auto* rightLayout = new QVBoxLayout(rightBox);
    rightLayout->setContentsMargins(4, 0, 0, 0);
    auto* histLabel = new QLabel("История операций (последние 20):", rightBox);
    histLabel->setObjectName("SubtitleLabel");
    historyTable = new QTableWidget(0, 3, rightBox);
    historyTable->setHorizontalHeaderLabels({"Дата и время", "Операция", "Сумма"});
    historyTable->verticalHeader()->setVisible(false);
    historyTable->horizontalHeader()->setStretchLastSection(true);
    historyTable->setAlternatingRowColors(true);
    historyTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    rightLayout->addWidget(histLabel);
    rightLayout->addWidget(historyTable);

    splitter->setStretchFactor(0, 2);
    splitter->setStretchFactor(1, 3);

    connect(ejectBtn, &QPushButton::clicked, this, &AtmWindow::onEjectCard);
    connect(changePinBtn, &QPushButton::clicked, this, &AtmWindow::onChangePin);
    connect(depositBtn, &QPushButton::clicked, this, &AtmWindow::onDeposit);
    connect(withdrawBtn, &QPushButton::clicked, this, &AtmWindow::onWithdraw);
    connect(refreshBtn, &QPushButton::clicked, this, &AtmWindow::onRefreshUserData);
    connect(accountsTable, &QTableWidget::itemSelectionChanged, this, &AtmWindow::onAccountSelected);

    root->addLayout(topBar);
    root->addLayout(actionsRow);
    root->addWidget(splitter, 1);
    return page;
}

QWidget* AtmWindow::createAdminPage() {
    auto* page = new QWidget(this);
    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(14, 14, 14, 14);
    root->setSpacing(10);

    auto* topBar = new QHBoxLayout();
    auto* title = new QLabel("Панель администратора", page);
    title->setObjectName("TitleLabel");
    auto* changePassBtn = new QPushButton("Сменить пароль админа", page);
    auto* logoutBtn = new QPushButton("Выйти", page);

    topBar->addWidget(title, 1);
    topBar->addWidget(changePassBtn);
    topBar->addWidget(logoutBtn);

    auto* actionsRow = new QHBoxLayout();
    auto* createUserBtn = new QPushButton("Создать клиента", page);
    auto* openAccBtn = new QPushButton("Открыть счёт клиенту", page);
    auto* viewAccsBtn = new QPushButton("Счета клиента", page);
    auto* unblockBtn = new QPushButton("Разблокировать карту", page);
    auto* refreshBtn = new QPushButton("Обновить", page);

    actionsRow->addWidget(createUserBtn);
    actionsRow->addWidget(openAccBtn);
    actionsRow->addWidget(viewAccsBtn);
    actionsRow->addWidget(unblockBtn);
    actionsRow->addStretch();
    actionsRow->addWidget(refreshBtn);

    usersTable = new QTableWidget(0, 4, page);
    usersTable->setHorizontalHeaderLabels({"ID", "ФИО клиента", "Номер карты", "Статус"});
    usersTable->verticalHeader()->setVisible(false);
    usersTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    usersTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    usersTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    usersTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    usersTable->setAlternatingRowColors(true);
    usersTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    usersTable->setSelectionMode(QAbstractItemView::SingleSelection);
    usersTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    connect(createUserBtn, &QPushButton::clicked, this, &AtmWindow::onCreateUser);
    connect(openAccBtn, &QPushButton::clicked, this, &AtmWindow::onOpenAccount);
    connect(viewAccsBtn, &QPushButton::clicked, this, &AtmWindow::onShowUserAccounts);
    connect(unblockBtn, &QPushButton::clicked, this, &AtmWindow::onUnblockUser);
    connect(refreshBtn, &QPushButton::clicked, this, &AtmWindow::onRefreshAdminData);
    connect(changePassBtn, &QPushButton::clicked, this, &AtmWindow::onChangeAdminPassword);
    connect(logoutBtn, &QPushButton::clicked, this, &AtmWindow::onAdminLogout);

    root->addLayout(topBar);
    root->addLayout(actionsRow);
    root->addWidget(usersTable, 1);
    return page;
}

void AtmWindow::syncWithFsm() {
    switch (session.fsm.get_state()) {
        case States::Main_menu:
            cardEdit->clear();
            stack->setCurrentIndex(PAGE_MAIN_MENU);
            cardEdit->setFocus();
            break;
        case States::Card_inserted:
            pinEdit->clear();
            pinStatusLabel->clear();
            if (session.user) {
                pinCardLabel->setText("Карта: " + QString::fromStdString(session.user->maskedCard()));
            }
            stack->setCurrentIndex(PAGE_PIN);
            pinEdit->setFocus();
            break;
        case States::Card_blocked:
            auth.ejectCard();
            QMessageBox::warning(this, "Карта заблокирована",
                                 "Превышено число попыток. Карта заблокирована и извлечена.");
            syncWithFsm();
            break;
        case States::User_authentificated:
            if (session.user) {
                userHeaderLabel->setText(
                    QString::fromStdString(session.user->get_full_name()) + " (" +
                    QString::fromStdString(session.user->maskedCard()) + ")");
            }
            stack->setCurrentIndex(PAGE_USER);
            onRefreshUserData();
            break;
        case States::Admin:
            stack->setCurrentIndex(PAGE_ADMIN);
            onRefreshAdminData();
            break;
    }
}

void AtmWindow::onInsertCard() {
    const std::string card = cardEdit->text().trimmed().toStdString();
    try {
        const InsCardRes res = auth.insertCard(card);
        if (res == InsCardRes::Not_found) {
            QMessageBox::warning(this, "Ошибка", "Карта не найдена.");
        } else if (res == InsCardRes::CardBlocked) {
            QMessageBox::warning(this, "Карта заблокирована",
                                 "Карта заблокирована. Обратитесь к администратору.");
        } else {
            syncWithFsm();
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка БД", QString::fromUtf8(e.what()));
    }
}

void AtmWindow::onAdminLogin() {
    bool ok = false;
    const QString pass = QInputDialog::getText(
        this, "Вход администратора", "Введите пароль администратора:",
        QLineEdit::Password, "", &ok);
    if (!ok) return;

    try {
        if (!auth.adminLogin(pass.toStdString())) {
            QMessageBox::warning(this, "Отказ", "Неверный пароль администратора.");
            return;
        }
        syncWithFsm();
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка БД", QString::fromUtf8(e.what()));
    }
}

void AtmWindow::onSubmitPin() {
    const std::string pin = pinEdit->text().toStdString();
    try {
        const PINCheck check = auth.enterPIN(pin);
        if (check.res == PinRes::Accepted) {
            syncWithFsm();
        } else if (check.res == PinRes::WrongPIN) {
            pinEdit->clear();
            pinStatusLabel->setText(
                QString("Неверный PIN. Осталось попыток: %1").arg(check.attempts_left));
        } else if (check.res == PinRes::CardBlocked) {
            syncWithFsm();
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка", QString::fromUtf8(e.what()));
    }
}

void AtmWindow::onEjectCard() {
    try {
        auth.ejectCard();
        syncWithFsm();
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка", QString::fromUtf8(e.what()));
    }
}

long long AtmWindow::selectedAccountId() const {
    const int row = accountsTable->currentRow();
    if (row < 0) return -1;
    const auto* item = accountsTable->item(row, 0);
    return item ? item->text().toLongLong() : -1;
}

void AtmWindow::onRefreshUserData() {
    try {
        const long long prevAccId = selectedAccountId();
        const auto accs = bank.myAccounts();
        accountsTable->setRowCount(static_cast<int>(accs.size()));

        int rowToSelect = accs.empty() ? -1 : 0;
        for (int i = 0; i < static_cast<int>(accs.size()); ++i) {
            accountsTable->setItem(i, 0, new QTableWidgetItem(QString::number(accs[i].get_id())));
            accountsTable->setItem(i, 1, new QTableWidgetItem(QString::number(accs[i].get_balance())));
            if (accs[i].get_id() == prevAccId) {
                rowToSelect = i;
            }
        }

        if (rowToSelect >= 0) {
            accountsTable->selectRow(rowToSelect);
            loadHistoryForAccount(accs[rowToSelect].get_id());
        } else {
            historyTable->setRowCount(0);
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка", QString::fromUtf8(e.what()));
    }
}

void AtmWindow::onAccountSelected() {
    const long long accId = selectedAccountId();
    if (accId >= 0) {
        loadHistoryForAccount(accId);
    }
}

void AtmWindow::loadHistoryForAccount(long long accId) {
    try {
        const auto hist = bank.history(accId, 20);
        if (!hist) {
            historyTable->setRowCount(0);
            return;
        }
        historyTable->setRowCount(static_cast<int>(hist->size()));
        for (int i = 0; i < static_cast<int>(hist->size()); ++i) {
            const auto& op = (*hist)[i];
            historyTable->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(op.createdAt)));
            historyTable->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(display_type(op.type))));
            historyTable->setItem(i, 2, new QTableWidgetItem(QString::number(op.amount)));
        }
        historyTable->resizeColumnsToContents();
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка", QString::fromUtf8(e.what()));
    }
}

void AtmWindow::onDeposit() {
    const long long accId = selectedAccountId();
    if (accId < 0) {
        QMessageBox::information(this, "Выбор счёта", "Сначала выберите счёт в таблице.");
        return;
    }

    bool ok = false;
    const int amount = QInputDialog::getInt(
        this, "Пополнение счёта",
        QString("Счёт №%1. Введите сумму (кратна 5):").arg(accId),
        100, 5, 100000000, 5, &ok);
    if (!ok) return;

    try {
        const MoneyResult res = bank.deposit(accId, amount);
        if (res == MoneyResult::Success) {
            QMessageBox::information(this, "Успешно", "Счёт пополнен.");
            onRefreshUserData();
        } else if (res == MoneyResult::InvalidAmount) {
            QMessageBox::warning(this, "Некорректная сумма", "Сумма должна быть больше 0 и кратна 5.");
        } else {
            QMessageBox::warning(this, "Ошибка", "Счёт не найден.");
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка БД", QString::fromUtf8(e.what()));
    }
}

void AtmWindow::onWithdraw() {
    const long long accId = selectedAccountId();
    if (accId < 0) {
        QMessageBox::information(this, "Выбор счёта", "Сначала выберите счёт в таблице.");
        return;
    }

    bool ok = false;
    const int amount = QInputDialog::getInt(
        this, "Снятие наличных",
        QString("Счёт №%1. Введите сумму (кратна 5):").arg(accId),
        100, 5, 100000000, 5, &ok);
    if (!ok) return;

    try {
        const MoneyResult res = bank.withdraw(accId, amount);
        if (res == MoneyResult::Success) {
            QMessageBox::information(this, "Выдача наличных", "Возьмите наличные.");
            onRefreshUserData();
        } else if (res == MoneyResult::InvalidAmount) {
            QMessageBox::warning(this, "Некорректная сумма", "Сумма должна быть больше 0 и кратна 5.");
        } else if (res == MoneyResult::NotEnoughMoney) {
            QMessageBox::warning(this, "Отказ", "Недостаточно средств на счёте.");
        } else {
            QMessageBox::warning(this, "Ошибка", "Счёт не найден.");
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка БД", QString::fromUtf8(e.what()));
    }
}

void AtmWindow::onChangePin() {
    QDialog dlg(this);
    dlg.setWindowTitle("Смена PIN-кода");
    auto* form = new QFormLayout(&dlg);

    auto* oldEdit = new QLineEdit(&dlg);
    oldEdit->setEchoMode(QLineEdit::Password);
    oldEdit->setMaxLength(4);
    auto* newEdit = new QLineEdit(&dlg);
    newEdit->setEchoMode(QLineEdit::Password);
    newEdit->setMaxLength(4);

    form->addRow("Старый PIN:", oldEdit);
    form->addRow("Новый PIN (4 цифры):", newEdit);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted) return;

    try {
        const changePIN res = auth.changePinres(oldEdit->text().toStdString(), newEdit->text().toStdString());
        if (res == changePIN::Accepted) {
            QMessageBox::information(this, "Успешно", "PIN-код успешно изменён.");
        } else if (res == changePIN::WrongOldPIN) {
            QMessageBox::warning(this, "Ошибка", "Неверный старый PIN.");
        } else {
            QMessageBox::warning(this, "Ошибка", "Новый PIN должен состоять ровно из 4 цифр.");
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка", QString::fromUtf8(e.what()));
    }
}

long long AtmWindow::selectedAdminUserId() const {
    const int row = usersTable->currentRow();
    if (row < 0) return -1;
    const auto* item = usersTable->item(row, 0);
    return item ? item->text().toLongLong() : -1;
}

void AtmWindow::onRefreshAdminData() {
    try {
        const auto allUsers = admin.get_users();
        usersTable->setRowCount(static_cast<int>(allUsers.size()));
        for (int i = 0; i < static_cast<int>(allUsers.size()); ++i) {
            const auto& u = allUsers[i];
            usersTable->setItem(i, 0, new QTableWidgetItem(QString::number(u.get_id())));
            usersTable->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(u.get_full_name())));
            usersTable->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(u.get_card_number())));
            auto* statusItem = new QTableWidgetItem(u.get_is_blocked() ? "ЗАБЛОКИРОВАН" : "АКТИВЕН");
            statusItem->setForeground(u.get_is_blocked() ? QColor("#B00000") : QColor("#006400"));
            usersTable->setItem(i, 3, statusItem);
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка БД", QString::fromUtf8(e.what()));
    }
}

void AtmWindow::onCreateUser() {
    QDialog dlg(this);
    dlg.setWindowTitle("Новый клиент");
    auto* form = new QFormLayout(&dlg);

    auto* nameEdit = new QLineEdit(&dlg);
    auto* newCardEdit = new QLineEdit(&dlg);
    newCardEdit->setMaxLength(16);
    auto* newPinEdit = new QLineEdit(&dlg);
    newPinEdit->setMaxLength(4);
    newPinEdit->setEchoMode(QLineEdit::Password);

    form->addRow("ФИО клиента:", nameEdit);
    form->addRow("Номер карты (16 цифр):", newCardEdit);
    form->addRow("PIN-код (4 цифры):", newPinEdit);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted) return;

    try {
        const CreateUserOutcome out = admin.createUser(
            nameEdit->text().trimmed().toStdString(),
            newCardEdit->text().trimmed().toStdString(),
            newPinEdit->text().toStdString());

        if (out.result == CreateUserResult::Success) {
            QMessageBox::information(
                this, "Клиент создан",
                QString("Создан клиент ID %1, открыт стартовый счёт №%2.")
                    .arg(out.userId).arg(out.accountId));
            onRefreshAdminData();
        } else if (out.result == CreateUserResult::InvalidName) {
            QMessageBox::warning(this, "Ошибка", "Имя не может быть пустым.");
        } else if (out.result == CreateUserResult::InvalidCardNumber) {
            QMessageBox::warning(this, "Ошибка", "Номер карты должен состоять из 16 цифр.");
        } else if (out.result == CreateUserResult::InvalidPin) {
            QMessageBox::warning(this, "Ошибка", "PIN должен состоять из 4 цифр.");
        } else if (out.result == CreateUserResult::CardAlreadyExists) {
            QMessageBox::warning(this, "Ошибка", "Клиент с такой картой уже существует.");
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка БД", QString::fromUtf8(e.what()));
    }
}

void AtmWindow::onOpenAccount() {
    const long long uid = selectedAdminUserId();
    if (uid < 0) {
        QMessageBox::information(this, "Выбор клиента", "Выберите клиента в таблице.");
        return;
    }

    try {
        const auto accId = admin.openAccount(uid);
        if (accId) {
            QMessageBox::information(this, "Счёт открыт",
                                     QString("Открыт новый счёт №%1.").arg(*accId));
        } else {
            QMessageBox::warning(this, "Ошибка", "Клиент не найден.");
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка БД", QString::fromUtf8(e.what()));
    }
}

void AtmWindow::onShowUserAccounts() {
    const long long uid = selectedAdminUserId();
    if (uid < 0) {
        QMessageBox::information(this, "Выбор клиента", "Выберите клиента в таблице.");
        return;
    }

    try {
        const auto accs = admin.accountsOf(uid);
        if (accs.empty()) {
            QMessageBox::information(this, "Счета клиента", "У клиента нет счетов.");
            return;
        }
        QString text;
        for (const auto& a : accs) {
            text += QString("Счёт №%1 — Баланс: %2 валюты\n")
                        .arg(a.get_id()).arg(a.get_balance());
        }
        QMessageBox::information(this, QString("Счета клиента ID %1").arg(uid), text);
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка БД", QString::fromUtf8(e.what()));
    }
}

void AtmWindow::onUnblockUser() {
    const long long uid = selectedAdminUserId();
    if (uid < 0) {
        QMessageBox::information(this, "Выбор клиента", "Выберите клиента в таблице.");
        return;
    }

    try {
        if (admin.unblockUser(uid)) {
            QMessageBox::information(this, "Успешно", "Карта клиента разблокирована.");
            onRefreshAdminData();
        } else {
            QMessageBox::warning(this, "Ошибка", "Клиент не найден.");
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка БД", QString::fromUtf8(e.what()));
    }
}

void AtmWindow::onChangeAdminPassword() {
    bool ok = false;
    const QString pass = QInputDialog::getText(
        this, "Смена пароля администратора",
        "Новый пароль (минимум 4 символа):",
        QLineEdit::Password, "", &ok);
    if (!ok) return;

    try {
        if (admin.changeAdminPassword(pass.toStdString())) {
            QMessageBox::information(this, "Успешно", "Пароль администратора изменён.");
        } else {
            QMessageBox::warning(this, "Ошибка", "Пароль слишком короткий (нужно минимум 4 символа).");
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка БД", QString::fromUtf8(e.what()));
    }
}

void AtmWindow::onAdminLogout() {
    try {
        auth.adminLogout();
        syncWithFsm();
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка", QString::fromUtf8(e.what()));
    }
}