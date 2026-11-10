#include "atmstates.h"
#include <map>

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