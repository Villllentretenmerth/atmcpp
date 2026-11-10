#pragma once
#include <map>
#include <string>

enum class States{
    Main_menu, 
    Card_inserted,
    User_authentificated,
    Card_blocked,
    Admin
};

enum class Events{
    Insert_card,
    PIN_correct,
    PIN_incorrect,
    Attempts_over,
    Eject_card,
    Admin_login, 
    Admin_logout
};

class Atmstmach{
    using Conversions = std::map<std::pair<States, Events>, States>;
    static const Conversions& conversions();
    States state = States::Main_menu;

public:
    States get_state() const {return state; }
    
    bool can_converse(Events event) const;
    void converse(Events event);

    static std::string toString(States state);
    static std::string toString(Events event);

};