#include "bank_rules/bank_service.h"
#include <stdexcept>

static const long long MIN_BANKNOTE = 5;

long long BankService::currentUserId() const {
    if (!session.isAuth()) throw std::logic_error("Клиент не авторизован\n");
    return session.user->get_id();
}

std::optional<Account> BankService::ownAccount(long long accountId) {
    const long long userId = currentUserId();
    std::optional<Account> account = accounts.findAccount(accountId);
    if (!account || account->get_uid() != userId) return std::nullopt;
    return account;
}

std::vector<Account> BankService::myAccounts() {
    return accounts.AccountOfUser(currentUserId());
}

MoneyResult BankService::deposit(long long accountId, long long amount) {
   if (amount <= 0 || amount % MIN_BANKNOTE != 0) return MoneyResult::InvalidAmount;
    if (!ownAccount(accountId)) return MoneyResult::AccountNotFound;
    accounts.deposit(accountId, amount);
    return MoneyResult::Success;
}

MoneyResult BankService::withdraw(long long accountId, long long amount) {
    if (amount <= 0 || amount % MIN_BANKNOTE != 0) return MoneyResult::InvalidAmount;
    const std::optional<Account> account = ownAccount(accountId);
    if (!account) return MoneyResult::AccountNotFound;
    if (!account->can_withdraw(amount)) return MoneyResult::NotEnoughMoney;
    if (!accounts.withdraw(accountId, amount)) return MoneyResult::NotEnoughMoney;
    return MoneyResult::Success;
}

std::optional<std::vector<Operation_log>> BankService::history(long long accountId, int limit) {
    if (!ownAccount(accountId)) return std::nullopt;
    return operations.history(accountId, limit);
}