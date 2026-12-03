#pragma once

#include <QMainWindow>
#include <QStackedWidget>
#include <QLabel>
#include <QLineEdit>
#include <QTableWidget>
#include <QPushButton>

#include "bank_rules/admin_service.h"
#include "bank_rules/auth_rules.h"
#include "bank_rules/bank_service.h"
#include "bank_rules/session.h"

class AtmWindow : public QMainWindow {
    Q_OBJECT

public:
    AtmWindow(AuthRules& auth, BankService& bank, AdminService& admin,
              Session& session, QWidget* parent = nullptr);

private slots:
    void onInsertCard();
    void onAdminLogin();

    
    void onSubmitPin();
    void onEjectCard();

    
    void onRefreshUserData();
    void onAccountSelected();
    void onDeposit();
    void onWithdraw();
    void onChangePin();

    
    void onRefreshAdminData();
    void onCreateUser();
    void onOpenAccount();
    void onShowUserAccounts();
    void onUnblockUser();
    void onChangeAdminPassword();
    void onAdminLogout();

private:
    void setupStyle();
    QWidget* createMainMenuPage();
    QWidget* createPinPage();
    QWidget* createUserPage();
    QWidget* createAdminPage();

    void syncWithFsm();
    long long selectedAccountId() const;
    long long selectedAdminUserId() const;
    void loadHistoryForAccount(long long accId);

    AuthRules& auth;
    BankService& bank;
    AdminService& admin;
    Session& session;

    QStackedWidget* stack = nullptr;

    QLineEdit* cardEdit = nullptr;


    QLabel* pinCardLabel = nullptr;
    QLabel* pinStatusLabel = nullptr;
    QLineEdit* pinEdit = nullptr;

    
    QLabel* userHeaderLabel = nullptr;
    QTableWidget* accountsTable = nullptr;
    QTableWidget* historyTable = nullptr;

    QTableWidget* usersTable = nullptr;
};
