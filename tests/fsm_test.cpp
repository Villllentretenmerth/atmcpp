#include <gtest/gtest.h>
#include "finstmach/atmstates.h"

TEST(Atmstmach, StartsInMainMenu) {
    Atmstmach fsm;
    EXPECT_EQ(fsm.get_state(), States::Main_menu);
}

TEST(Atmstmach, AcceptsOnlyLegalTransitions) {
    Atmstmach fsm;
    EXPECT_TRUE(fsm.can_converse(Events::Insert_card));
    EXPECT_TRUE(fsm.can_converse(Events::Admin_login));
    EXPECT_FALSE(fsm.can_converse(Events::Eject_card));
    EXPECT_FALSE(fsm.can_converse(Events::PIN_correct));
}

TEST(Atmstmach, InsertCardTransitionsToCardInserted) {
    Atmstmach fsm;
    fsm.converse(Events::Insert_card);
    EXPECT_EQ(fsm.get_state(), States::Card_inserted);
}

TEST(Atmstmach, PinCorrectTransitionsToAuthenticated) {
    Atmstmach fsm;
    fsm.converse(Events::Insert_card);
    fsm.converse(Events::PIN_correct);
    EXPECT_EQ(fsm.get_state(), States::User_authentificated);
}

TEST(Atmstmach, PinIncorrectStaysInCardInserted) {
    Atmstmach fsm;
    fsm.converse(Events::Insert_card);
    fsm.converse(Events::PIN_incorrect);
    EXPECT_EQ(fsm.get_state(), States::Card_inserted);
}

TEST(Atmstmach, BlockedAfterExhaustedAttempts) {
    Atmstmach fsm;
    fsm.converse(Events::Insert_card);
    fsm.converse(Events::Attempts_over);
    EXPECT_EQ(fsm.get_state(), States::Card_blocked);
}

TEST(Atmstmach, EjectFromBlockedReturnsToMainMenu) {
    Atmstmach fsm;
    fsm.converse(Events::Insert_card);
    fsm.converse(Events::Attempts_over);
    fsm.converse(Events::Eject_card);
    EXPECT_EQ(fsm.get_state(), States::Main_menu);
}

TEST(Atmstmach, EjectFromAuthenticatedReturnsToMainMenu) {
    Atmstmach fsm;
    fsm.converse(Events::Insert_card);
    fsm.converse(Events::PIN_correct);
    fsm.converse(Events::Eject_card);
    EXPECT_EQ(fsm.get_state(), States::Main_menu);
}

TEST(Atmstmach, AdminLoginLogoutCycle) {
    Atmstmach fsm;
    fsm.converse(Events::Admin_login);
    EXPECT_EQ(fsm.get_state(), States::Admin);
    fsm.converse(Events::Admin_logout);
    EXPECT_EQ(fsm.get_state(), States::Main_menu);
}

TEST(Atmstmach, InvalidTransitionThrows) {
    Atmstmach fsm;
    EXPECT_THROW(fsm.converse(Events::Eject_card), std::logic_error);
}
