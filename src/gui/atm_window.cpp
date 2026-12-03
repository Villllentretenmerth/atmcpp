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

