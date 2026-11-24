#include <gtest/gtest.h>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "bank_rules/bank_service.h"
#include "bank_rules/bank_rules.h"
#include "bank_rules/session.h"
#include "obj/account.h"
#include "obj/operation.h"
#include "obj/user.h"

namespace {

class FakeAccountRules : public IAccountRules {
public:
    std::vector<Account> accounts;
    std::map<long long, long long> balances;
    long long nextId = 1;

    long long createAccount(long long uid) override {
        const long long id = nextId++;
        accounts.push_back(Account(id, uid, 0));
        balances[id] = 0;
        return id;
    }

    std::vector<Account> AccountOfUser(long long uid) override {
        std::vector<Account> result;
        for (const auto& acc : accounts) {
            if (acc.get_uid() == uid) result.push_back(acc);
        }
        return result;
    }

    std::optional<Account> findAccount(long long acc_id) override {
        const auto it = balances.find(acc_id);
        if (it == balances.end()) return std::nullopt;
        for (const auto& acc : accounts) {
            if (acc.get_id() == acc_id) {
                return Account(acc_id, acc.get_uid(), it->second);
            }
        }
        return std::nullopt;
    }

    void deposit(long long acc_id, long long amount) override {
        balances[acc_id] += amount;
    }

    bool withdraw(long long acc_id, long long amount) override {
        const auto it = balances.find(acc_id);
        if (it == balances.end()) return false;
        if (amount > it->second) return false;
        it->second -= amount;
        return true;
    }
};

class FakeOperationRules : public IOperationRules {
public:
    std::vector<Operation_log> operations;

    std::vector<Operation_log> history(long long acc_id, int limit) override {
        std::vector<Operation_log> result;
        for (const auto& op : operations) {
            if (op.accountId == acc_id) result.push_back(op);
        }
        return result;
    }

    void record(long long acc_id, OperationType type, long long amount) {
        Operation_log op;
        op.accountId = acc_id;
        op.type = type;
        op.amount = amount;
        operations.push_back(op);
    }
};

Session makeAuthenticatedSession(long long userId) {
    Session session;
    session.fsm.converse(Events::Insert_card);
    session.fsm.converse(Events::PIN_correct);
    session.user = User(userId, "Ivanov Ivanov", "4111111111111111", "pin_hash", 0, false);
    return session;
}

}  // namespace

TEST(BankService, DepositRejectsInvalidAmount) {
    FakeAccountRules accounts;
    FakeOperationRules operations;
    Session session = makeAuthenticatedSession(7);
    BankService bank(accounts, operations, session);

    EXPECT_EQ(bank.deposit(1, 0), MoneyResult::InvalidAmount);
    EXPECT_EQ(bank.deposit(1, -10), MoneyResult::InvalidAmount);
    EXPECT_EQ(bank.deposit(1, 7), MoneyResult::InvalidAmount);
}

TEST(BankService, DepositSuccessAddsMoney) {
    FakeAccountRules accounts;
    FakeOperationRules operations;
    Session session = makeAuthenticatedSession(7);
    BankService bank(accounts, operations, session);

    const long long accId = accounts.createAccount(7);
    accounts.balances[accId] = 100;

    EXPECT_EQ(bank.deposit(accId, 50), MoneyResult::Success);
    EXPECT_EQ(accounts.balances[accId], 150LL);
}

TEST(BankService, DepositUnknownAccount) {
    FakeAccountRules accounts;
    FakeOperationRules operations;
    Session session = makeAuthenticatedSession(7);
    BankService bank(accounts, operations, session);

    EXPECT_EQ(bank.deposit(999, 50), MoneyResult::AccountNotFound);
}

TEST(BankService, WithdrawRejectsInvalidAmount) {
    FakeAccountRules accounts;
    FakeOperationRules operations;
    Session session = makeAuthenticatedSession(7);
    BankService bank(accounts, operations, session);

    EXPECT_EQ(bank.withdraw(1, 0), MoneyResult::InvalidAmount);
    EXPECT_EQ(bank.withdraw(1, -10), MoneyResult::InvalidAmount);
    EXPECT_EQ(bank.withdraw(1, 7), MoneyResult::InvalidAmount);
}

TEST(BankService, WithdrawSuccess) {
    FakeAccountRules accounts;
    FakeOperationRules operations;
    Session session = makeAuthenticatedSession(7);
    BankService bank(accounts, operations, session);

    const long long accId = accounts.createAccount(7);
    accounts.balances[accId] = 100;

    EXPECT_EQ(bank.withdraw(accId, 40), MoneyResult::Success);
    EXPECT_EQ(accounts.balances[accId], 60LL);
}

TEST(BankService, WithdrawNotEnoughMoney) {
    FakeAccountRules accounts;
    FakeOperationRules operations;
    Session session = makeAuthenticatedSession(7);
    BankService bank(accounts, operations, session);

    const long long accId = accounts.createAccount(7);
    accounts.balances[accId] = 30;

    EXPECT_EQ(bank.withdraw(accId, 40), MoneyResult::NotEnoughMoney);
    EXPECT_EQ(accounts.balances[accId], 30LL);
}

TEST(BankService, WithdrawUnknownAccount) {
    FakeAccountRules accounts;
    FakeOperationRules operations;
    Session session = makeAuthenticatedSession(7);
    BankService bank(accounts, operations, session);

    EXPECT_EQ(bank.withdraw(999, 40), MoneyResult::AccountNotFound);
}

TEST(BankService, MyAccountsReturnsOnlyOwnAccounts) {
    FakeAccountRules accounts;
    FakeOperationRules operations;
    Session session = makeAuthenticatedSession(7);
    BankService bank(accounts, operations, session);

    accounts.createAccount(7);
    accounts.createAccount(7);
    accounts.createAccount(8);

    const auto own = bank.myAccounts();
    EXPECT_EQ(own.size(), 2u);
}

TEST(BankService, HistoryReturnsOperations) {
    FakeAccountRules accounts;
    FakeOperationRules operations;
    Session session = makeAuthenticatedSession(7);
    BankService bank(accounts, operations, session);

    const long long accId = accounts.createAccount(7);
    operations.record(accId, OperationType::Deposit, 50);
    operations.record(accId, OperationType::Withdraw, 20);

    const auto history = bank.history(accId, 20);
    ASSERT_TRUE(history.has_value());
    EXPECT_EQ(history->size(), 2u);
    EXPECT_EQ((*history)[0].amount, 50LL);
    EXPECT_EQ((*history)[1].amount, 20LL);
}
