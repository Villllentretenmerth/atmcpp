#pragma once
#include <string>
#include "bank_rules/bank_rules.h"
#include "hashing/PINtohash.h"
#include "bank_rules/session.h"

enum class InsCardRes {Accepted, Not_found, CardBlocked};

enum class PinRes {Accepted, WrongPIN, CardBlocked};

struct PINCheck{
    PinRes res;
    int attempts_left;
};

enum class changePIN {Accepted, WrongOldPIN, InvalidNewPIN};

class AuthRules{
    IUserRules& users;
    IAdminRules& admin;
    const IPinHasher& hasher;
    Session& session;

public:
    AuthRules::AuthRules(IUserRules& users, IAdminRules& admin, const IPinHasher& hasher, Session& session)
    : users(users), admin(admin), hasher(hasher), session(session) {}

    InsCardRes insertCard(const std::string& card_num);
    PINCheck enterPIN(const std::string& pin);
    void ejectCard();
    changePIN changePinres(const std::string& Old_pin, const std::string& New_pin);

    bool adminLogin(const std::string& pass);
    void adminLogout();
    bool checkAdminPass(const std::string& defaultpass);
};