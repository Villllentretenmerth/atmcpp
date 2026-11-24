#include <gtest/gtest.h>
#include "obj/user.h"

TEST(User, IsValidCardNumber) {
    EXPECT_TRUE(User::isValidCardNumber("4111111111111111"));
    EXPECT_FALSE(User::isValidCardNumber("411111111111111"));
    EXPECT_FALSE(User::isValidCardNumber("41111111111111111"));
    EXPECT_FALSE(User::isValidCardNumber("4111a11111111111"));
}

TEST(User, IsValidPin) {
    EXPECT_TRUE(User::isValidPin("1234"));
    EXPECT_FALSE(User::isValidPin("123"));
    EXPECT_FALSE(User::isValidPin("12a4"));
}

TEST(User, MaskedCard) {
    const User user(7, "Ivanov Ivan Ivanovich", "4111111111111111", "pin_hash", 0, false);
    EXPECT_EQ(user.maskedCard(), "**** **** **** 1111");
}

TEST(User, FailedAttemptsBlockCard) {
    User user(7, "Ivanov", "4111111111111111", "pin_hash", 0, false);

    EXPECT_FALSE(user.register_fail_attempt());
    EXPECT_EQ(user.get_attempts_left(), 2);

    EXPECT_FALSE(user.register_fail_attempt());
    EXPECT_EQ(user.get_attempts_left(), 1);

    EXPECT_TRUE(user.register_fail_attempt());
    EXPECT_TRUE(user.get_is_blocked());
    EXPECT_EQ(user.get_attempts_left(), 0);
}

TEST(User, ResetFailedAttempts) {
    User user(7, "Ivanov", "4111111111111111", "pin_hash", 2, false);
    user.reset_failed_attempts();
    EXPECT_FALSE(user.get_is_blocked());
    EXPECT_EQ(user.get_attempts_left(), User::num_of_max_fail_attemps);
}

TEST(User, UnblockClearsAttempts) {
    User user(7, "Ivanov", "4111111111111111", "pin_hash", 3, true);
    user.unblock();
    EXPECT_FALSE(user.get_is_blocked());
    EXPECT_EQ(user.get_attempts_left(), User::num_of_max_fail_attemps);
}
