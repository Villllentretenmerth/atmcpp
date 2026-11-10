#pragma once

#include <string>

class Pinhasher{
    std::string compute(const std::string& salt, const std::string& pin, int iters) const;
    std::string rand_salt() const;
    int iter;
    
public:    
    Pinhasher(int iter = 10000);
    std::string hash(const std::string& pin) const;

    bool verify(const std::string& pin, const std::string& saved);
};