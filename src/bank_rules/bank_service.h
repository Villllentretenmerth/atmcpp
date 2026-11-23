#pragma once
#include <optional>
#include <vector>
#include "bank_rules/session.h"
#include "bank_rules/bank_rules.h"

enum class MoneyResult { Success, InvalidAmount, AccountNotFound, NotEnoughMoney };

class BankService {
    long long currentUserId() const;
    std::optional<Account> ownAccount(long long accountId);

    IAccountRules& accounts;
    IOperationRules& operations;
    Session& session;

public:
    BankService(IAccountRules& accounts, IOperationRules& operations, Session& session)
    : accounts(accounts), operations(operations), session(session) {}

    std::vector<Account> myAccounts();

    MoneyResult deposit(long long accountId, long long amount);
    MoneyResult withdraw(long long accountId, long long amount);

    std::optional<std::vector<Operation_log>> history(long long accountId, int limit = 20);    
};