#pragma once
#include "finstmach/atmstates.h"
#include "obj/user.h"
#include <optional>

struct Session {
    Atmstmach fsm;
    std::optional<User> user;

    bool isAuth() const {return fsm.get_state() == States::User_authentificated && user.has_value();}
};