#pragma once

#include <string>

enum class InsCardRes {Accepted, Not_found, CardBlocked};

enum class PinRes {Accepted, WrongPIN, CardBlocked};
struct PINCheck{
    PinRes res;
    int attempts_left;
};

enum class changePIN {Accepted, WrongOldPIN, InvalidNewPIN};

class AuthRules{
    
};