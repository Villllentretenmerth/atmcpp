#pragma once
#include <optional>
#include <string>
#include <vector>
#include "obj/account.h"
#include "obj/operation.h"
#include "obj/user.h"

class IUserRules {
public:
    virtual ~IUserRules() = default;
    virtual long long createUser(const std::string& card_number, const std::string& full_name, const std::string& pin_hash) = 0;
    virtual std::optional<User> findUserbyId(long long id) = 0;
    virtual std::optional<User> findUserbyCard(const std::string& card_number) = 0;
    virtual std::vector<User> findAllUsers() = 0;
    virtual void saveSecurityState(const User& user) = 0;
    virtual void updatePINhash(const std::string& pin_hash, long long id) = 0;
};

class IAccountRules {
public:
    virtual ~IAccountRules() = default;
    virtual long long createAccount(long long uid) = 0;
    virtual std::vector<Account> AccountOfUser(long long uid) = 0;
    virtual std::optional<Account> findAccount(long long acc_id) = 0;
    virtual void deposit(long long acc_id, long long amount) = 0;
    virtual bool withdraw(long long acc_id, long long amount) = 0;
};

class IOperationRules {
public:
    virtual ~IOperationRules() = default;
    virtual std::vector<Operation_log> history(long long acc_id, int limit) = 0;
};

class IAdminRules {
public:
    virtual ~IAdminRules() = default;
    virtual std::optional<std::string> AdminPassHash() = 0;
    virtual void setAdminPass(const std::string& hash) = 0;
};