#pragma once

class Account{
    long long id;
    long long uid;
    long long balance;

public:
    Account(long long id, long long uid, long long balance):
        id(id), uid(uid), balance(balance) {} 

    long long get_id() const {return id;}
    long long get_uid() const {return uid;}    
    long long get_balance() const {return balance;}

    bool can_withdraw (long long amount) const {return amount > 0 && amount <= balance; }
};