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
        "select * from users where card_number = $1", pqxx::params{card_number}
    );
    if (res.empty()) return std::nullopt;
    return userFromRow(res[0]);
}

std::vector<User> Storage::findAllUsers() {
    pqxx::read_transaction tx(conn);
    std::vector<User> users;
    for (const auto& row : tx.exec("select * from users order by id")) {
        users.push_back(userFromRow(row));
    }
    return users;
}

void Storage::saveSecurityState(const User& user){
    pqxx::work tx(conn);
    pqxx::result res = tx.exec(
        "update users set failed_attempts = $1, is_blocked = $2 where id = $3",
        pqxx::params{user.get_failed_attempts(), user.get_is_blocked(), user.get_id()}
    );
    tx.commit();
}

void Storage::updatePINhash(const std::string& pin_hash, long long id){
    pqxx::work tx(conn);
    pqxx::result res = tx.exec(
        "update users set pin_hash = $1 where id = $2", pqxx::params{pin_hash, id}
    );
    tx.commit();
}

//account and operations
Account accfromrow(const pqxx::row_ref& row){
    return Account(row["id"].as<long long>(), row["uid"].as<long long>(), row["balance"].as<long long>());
}

void addOperation(pqxx::work& tx, long long acc_id, const std::string& type, long long amount){
    tx.exec(
        "insert into operations(acc_id, type, amount) values ($1, $2, $3)", pqxx::params{acc_id, type, amount}
    );
}

long long Storage::createAccount(long long uid){
    pqxx::work tx(conn);
    pqxx::result res = tx.exec(
        "insert into accounts(uid) values ($1) returning id", pqxx::params{uid}
    );
    tx.commit();
    return res[0][0].as<long long>();
}

std::vector<Account> Storage::AccountOfUser(long long uid){
    pqxx::read_transaction tx(conn);
    std::vector<Account> accounts;
    for(const auto& row: tx.exec(
        "select * from accounts where uid = $1 order by id", pqxx::params{uid}
    )){
        accounts.push_back(accfromrow(row));
    }
    return accounts;
}

std::optional<Account> Storage::findAccount(long long acc_id){
    pqxx::read_transaction tx(conn);
    pqxx::result res = tx.exec(
        "select * from accounts where id = $1", pqxx::params{acc_id}
    );
    if (res.empty()) return std::nullopt;
    return accfromrow(res[0]);
}

void Storage::deposit(long long acc_id, long long amount){
    pqxx::work tx(conn);
    pqxx::result res = tx.exec(
        "update accounts set balance = balance + $1 where id = $2", pqxx::params{amount, acc_id}
    );
    addOperation(tx, acc_id, "deposit", amount);
    tx.commit();
}

bool Storage::withdraw(long long acc_id, long long amount){
    pqxx::work tx(conn);
    pqxx::result res = tx.exec(
        "update accounts set balance = balance - $1 where id = $2 and balance >= $1", pqxx::params{amount, acc_id}
    );
    if (res.affected_rows() == 0) return false;

    addOperation(tx, acc_id, "withdraw", amount);
    tx.commit();
    return true;
}

std::vector<Operation_log> Storage::history(long long acc_id, int limit){
    pqxx::read_transaction tx(conn);
    std::vector<Operation_log> opers;
    Operation_log op;
    for (const auto& row: tx.exec(
         "select id, acc_id, type, amount, "
         "to_char(created_at, 'DD.MM.YYYY HH24:MI') as created_at "
             "from operations where acc_id = $1 "
             "order by created_at desc, id desc limit $2", pqxx::params{acc_id, limit}
    )){
        op.id_op = row["id"].as<long long>();
        op.accountId = row["acc_id"].as<long long>();
        op.type = operationTypeFromDb(row["type"].as<std::string>()); 
        op.amount = row["amount"].as<long long>();
        op.createdAt = row["created_at"].as<std::string>();
        opers.push_back(op);
    }

    return opers;
}

std::optional<std::string> Storage::AdminPassHash(){
    pqxx::read_transaction tx(conn);
    pqxx::result res = tx.exec(
        "select password_hash from admin where id = 1"
    );
    if (res.empty()) return std::nullopt;
    return res[0]["password_hash"].as<std::string>();
}

void Storage::setAdminPass(const std::string& hash){
    pqxx::work tx(conn);
    pqxx::result res = tx.exec(
        "insert into admin(id, password_hash) values (1, $1) on conflict (id) do update set password_hash = excluded.password_hash",
        pqxx::params{hash}
    );
    tx.commit();
}