#pragma once
#include <string>
#include <vector>
#include <pqxx/pqxx>
#include <optional>
#include "obj/user.h"
#include "obj/account.h"
#include "obj/operation.h"
#include "bank_rules/bank_rules.h"

class Storage : public IUserRules,
                public IAccountRules,
                public IAdminRules,
                public IOperationRules {
    pqxx::connection conn;
public:
    Storage(const std::string& connectionUrl);

    void initSchema(const std::string& schemaPath);

    long long createUser(const std::string& card_number, const std::string& full_name, const std::string& pin_hash);
    std::optional<User> findUserbyId(long long id);
    std::optional<User> findUserbyCard(const std::string& card_number);
    std::vector<User> findAllUsers();
    void saveSecurityState(const User& user);
    void updatePINhash(const std::string& pin_hash, long long id);

    long long createAccount(long long uid);
    std::vector<Account> AccountOfUser(long long uid);
    std::optional<Account> findAccount(long long acc_id);
    void deposit(long long acc_id, long long amount);
    bool withdraw(long long acc_id, long long amount);
    std::vector<Operation_log> history(long long acc_id, int limit);
    
    std::optional<std::string> AdminPassHash();
    void setAdminPass(const std::string& hash);
};

