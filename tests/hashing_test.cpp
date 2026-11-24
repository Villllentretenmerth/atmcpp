#include <gtest/gtest.h>
#include <string>
#include <vector>

#include "hashing/PINtohash.h"
#include "hashing/SHA256.h"

TEST(Pinhasher, HashFormat) {
    Pinhasher hasher;
    const std::string saved = hasher.hash("1234");

    std::vector<std::string> parts;
    std::string cur;
    for (char c : saved) {
        if (c == '|') {
            parts.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    parts.push_back(cur);

    ASSERT_EQ(parts.size(), 4u);
    EXPECT_EQ(parts[0], "sha256");
    EXPECT_GT(std::stoi(parts[1]), 0);
    EXPECT_EQ(parts[2].size(), 32u);
    EXPECT_EQ(parts[3].size(), 64u);
}

TEST(Pinhasher, VerifyAcceptsCorrectPin) {
    Pinhasher hasher;
    const std::string saved = hasher.hash("1234");
    EXPECT_TRUE(hasher.verify("1234", saved));
}

TEST(Pinhasher, VerifyRejectsWrongPin) {
    Pinhasher hasher;
    const std::string saved = hasher.hash("1234");
    EXPECT_FALSE(hasher.verify("0000", saved));
}

TEST(Pinhasher, VerifyRejectsTamperedHash) {
    Pinhasher hasher;
    std::string saved = hasher.hash("1234");
    saved[saved.size() - 1] = (saved[saved.size() - 1] == '0') ? '1' : '0';
    EXPECT_FALSE(hasher.verify("1234", saved));
}

TEST(Pinhasher, VerifyRejectsMalformedHash) {
    Pinhasher hasher;
    EXPECT_FALSE(hasher.verify("1234", "md5|10000|0123456789abcdef0123456789abcdef|0123456789abcdef0123456789abcdef0123"));
    EXPECT_FALSE(hasher.verify("1234", "sha256|abc|0123456789abcdef0123456789abcdef|0123456789abcdef0123456789abcdef0123"));
    EXPECT_FALSE(hasher.verify("1234", "sha256|10000|0123456789abcdef0123456789abcdef"));
}

TEST(Pinhasher, HashUsesRandomSalt) {
    Pinhasher hasher;
    EXPECT_NE(hasher.hash("1234"), hasher.hash("1234"));
}

TEST(SHA256, KnownAnswerForEmptyString) {
    EXPECT_EQ(sha256(""), "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
}

TEST(SHA256, KnownAnswerForAbc) {
    EXPECT_EQ(sha256("abc"), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}
