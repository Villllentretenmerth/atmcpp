#include "db/storage.h"
#include <fstream>
#include <sstream>
#include <stdexcept>

static const std::string USER_COLUMNS =
    "id, full_name, card_number, pin_hash, failed_attempts, is_blocked";

static User userFromRow(const pqxx::row_ref& row) {
    return User(row["id"].as<long long>(),
                row["full_name"].as<std::string>(),
                row["card_number"].as<std::string>(),
                row["pin_hash"].as<std::string>(),
                row["failed_attempts"].as<int>(),
                row["is_blocked"].as<bool>());
}

Storage::Storage(const std::string& connectionUrl) : conn(connectionUrl) {}

void Storage::initSchema(const std::string& schemaPath) {
    std::ifstream file(schemaPath);
    if (!file) {
        throw std::runtime_error("Не найден файл схемы: " + schemaPath);
    }
    std::stringstream ss;
    ss << file.rdbuf();            

    pqxx::work tx(conn);
    tx.exec(ss.str());         
    tx.commit();
}

long long Storage::createUser(const std::string& card_number, const std::string& full_name, const std::string& pin_hash){
    pqxx::work tx(conn);
    pqxx::result res = tx.exec(
        "insert into users(full_name, card_number, pin_hash) values ($1, $2, $3) returning id", 
    pqxx::params{full_name, card_number, pin_hash});
    tx.commit();
    return res[0][0].as<long long>();
}

std::optional<User> Storage::findUserbyId(long long id){
    pqxx::read_transaction tx(conn);
    pqxx::result res = tx.exec(
        "select * from users where id = $1", pqxx::params{id}
    );
    if (res.empty()) return std::nullopt;
    return userFromRow(res[0]);
}

std::optional<User> Storage::findUserbyCard(const std::string& card_number){
    pqxx::read_transaction tx(conn);
    pqxx::result res = tx.exec(
        "selecct * from users where card_number = $1", pqxx::params{card_number}
    );
    if (res.empty()) return std::nullopt;
    return userFromRow(res[0]);
}

void Storage::saveSecurityState(const User& user){
    pqxx::work tx(conn);
    pqxx::result res = tx.exec(
        "update users set failed_attempts = $1, is_blocked = $2 where id = $3",
        pqxx::params{user.get_failed_attempts(), user.get_is_blocked(), user.get_id()}
    );
}

void Storage::updatePINhash(const std::string& pin_hash, long long id){
    pqxx::work tx(conn);
    pqxx::result res = tx.exec(
        "update users set pin_hash = $1 where id = $2", pqxx::params{pin_hash, id}
    );
    tx.commit();
}