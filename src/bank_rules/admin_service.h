#pragma once
#include <optional>
#include <string>
#include <vector>
#include "bank_rules/bank_rules.h"
#include "hashing/PINtohash.h"

enum class CreateUserResult { Success, InvalidName, InvalidCardNumber, InvalidPin, CardAlreadyExists };

struct CreateUserOutcome {
    CreateUserResult result;
    long long userId = 0;
    long long accountId = 0;
};

class AdminService {
    IUserRules& users;
    IAccountRules& accounts;
    IAdminRules& admin;
    const IPinHasher& hasher;

public:
    AdminService(IUserRules& users, IAccountRules& accounts, IAdminRules& admin, const IPinHasher& hasher)
    : users(users), accounts(accounts), admin(admin), hasher(hasher) {}

    CreateUserOutcome createUser(const std::string& fullName, const std::string& cardNumber, const std::string& pin);
    std::optional<long long> openAccount(long long userId);

    std::vector<User> get_users();
    std::vector<Account> accountsOf(long long userId);

    bool unblockUser(long long userId);
    bool changeAdminPassword(const std::string& newPassword);
};