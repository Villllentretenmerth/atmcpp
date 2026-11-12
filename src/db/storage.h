#pragma once
#include <string>
#include <pqxx/pqxx>
#include <optional>
#include "obj/user.h"

class Storage {
    pqxx::connection conn;
public:
    Storage(const std::string& connectionUrl);

    void initSchema(const std::string& schemaPath);

    long long createUser(const std::string& card_number, const std::string& full_name, const std::string& pin_hash);
    std::optional<User> findUserbyId(long long id);
    std::optional<User> findUserbyCard(const std::string& card_number);

    void saveSecurityState(const User& user);
    void updatePINhash(const std::string& pin_hash, long long id);

};

