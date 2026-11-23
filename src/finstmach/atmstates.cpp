#include "finstmach/atmstates.h"
#include <map>
#include <stdexcept>
#include <string>

const Atmstmach::Conversions& Atmstmach::conversions(){
    static const Conversions table = {
        {{States::Main_menu, Events::Insert_card}, States::Card_inserted},
        {{States::Main_menu, Events::Admin_login}, States::Admin }, 
        {{States::Card_inserted, Events::PIN_correct}, States::User_authentificated },
        {{States::Card_inserted, Events::PIN_incorrect}, States::Card_inserted},
        {{States::Card_inserted, Events::Attempts_over}, States::Card_blocked},
        {{States::Card_blocked, Events::Eject_card}, States::Main_menu},
        {{States::Card_inserted, Events::Eject_card}, States::Main_menu},
        {{States::User_authentificated, Events::Eject_card}, States::Main_menu},
        {{States::Admin, Events::Admin_logout}, States::Main_menu}
    };
    return table; 
}

bool Atmstmach::can_converse(Events event) const {
    return (conversions().count({state, event}) != 0);
}

void Atmstmach::converse(Events event){
    const auto object = conversions().find({state, event});
    if (object == conversions().end()){
        throw std::logic_error("Невозможно выполнить из состояния " + toString(event) + "событие " + toString(state) + "\n");
    }
    state = object->second;
}

std::string Atmstmach::toString(States state){
    switch (state){
    case States::Main_menu: return "ожидание карты";
    case States::Card_inserted: return "ввод PIN-кода";
    case States::Card_blocked: return "карта заблокирована";
    case States::User_authentificated: return "пользователь авторизован";
    case States::Admin: return "режим администратора";
    default:
        return "";
    }
}

std::string Atmstmach::toString(Events event){
    switch (event){
    case Events::Admin_login: return "администратор вошел";
    case Events::Admin_logout: return "администратор вышел";
    case Events::Attempts_over: return "попытки входа кончились";
    case Events::Eject_card: return "изьять карту";
    case Events::Insert_card: return "карта вставлена";
    case Events::PIN_correct: return "PIN корректен";
    case Events::PIN_incorrect: return "PIN некорректен";
    default:
        return "";
    }
}