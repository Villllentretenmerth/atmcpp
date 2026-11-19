#include "hashing/PINtohash.h"
#include "hashing/SHA256.h"
#include <random>
#include <vector>

Pinhasher::Pinhasher (int iter) : iter(iter < 1 ? 1 : iter){}

std::string Pinhasher::rand_salt() const {
    const char digits[] = "0123456789abcdef";
    std::random_device random;
    std::uniform_int_distribution<int> byte(0, 255);
    std::string salt;
    int b;
    for (int i = 0; i < 16; i++) {
        b = byte(random);
        salt += digits[b / 16];   
        salt += digits[b % 16];  
    }
    return salt;
}

std::string Pinhasher::compute(const std::string& salt, const std::string& pin, int iters) const {
    std::string res = sha256(salt + pin);
    for (int i = 1; i < iters; i++){
        res = sha256(res);
    }
    return res;
}

std::string Pinhasher::hash(const std::string& pin) const {
    std::string salt = rand_salt();
    return "sha256|"+ std::to_string(iter) + "|" + salt + "|" + compute(salt, pin, iter);  
}

bool Pinhasher::verify(const std::string& pin, const std::string& saved) const {
    std::vector<std::string> part;
    std::string cur;
    for (char c : saved) {
        if (c == '|') {
            part.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    part.push_back(cur);

    if (part.size() != 4 || part[0] != "sha256") return false;

    int saved_iters = 0;
    try {
        saved_iters = std::stoi(part[1]);
    } catch (const std::exception&) {
        return false;
    }
    if (saved_iters < 1 || saved_iters > 10000000) return false;

    const std::string salt = part[2];
    const std::string expect = part[3];
    const std::string predict = compute(salt, pin, saved_iters);

    if (predict.size() != expect.size()) return false;
    unsigned char diff = 0;
    for (size_t i = 0; i < predict.size(); i++) {
        diff |= static_cast<unsigned char>(expect[i] ^ predict[i]);
    }
    return diff == 0;
}