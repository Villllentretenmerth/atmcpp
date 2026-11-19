#pragma once

#include <string>

class IPinHasher {
public:
    virtual ~IPinHasher() = default;
    virtual std::string hash(const std::string& pin) const = 0;
    virtual bool verify(const std::string& pin, const std::string& saved) const = 0;
};

class Pinhasher: public IPinHasher {
    std::string compute(const std::string& salt, const std::string& pin, int iters) const;
    std::string rand_salt() const;
    int iter;
    
public:    
    Pinhasher(int iter = 10000);
    std::string hash(const std::string& pin) const;

    bool verify(const std::string& pin, const std::string& saved) const ;
};