#pragma once

#include <stdexcept>
#include <string>

enum class OperationType {Withdraw, Deposit};

inline std::string to_db_str(OperationType type){
    if (type == OperationType::Withdraw){
        return "withdraw";
    }
    else if (type == OperationType::Deposit){
        return "deposit";
    }
    else{
    return "";
    }
}

inline OperationType operationTypeFromDb(const std::string& s) {
    if (s == "deposit") return OperationType::Deposit;
    if (s == "withdraw") return OperationType::Withdraw;
    throw std::invalid_argument("Неизвестная операция: "+ s);
}

inline std::string display_type(OperationType type){
    if (type == OperationType::Withdraw){
        return "Снятие";
    }
    else if (type == OperationType::Deposit){
        return "Пополнение";
    }
    else{
    return "";
    }
}

struct Operation_log {
    long long id_op = 0;
    long long accountId = 0;
    OperationType type = OperationType::Deposit;
    long long amount = 0;
    std::string createdAt;
};