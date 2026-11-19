#include "bank_rules/auth_rules.h"

InsCardRes AuthRules::insertCard(const std::string& card_num){
    std::optional<User> user = users.findUserbyCard(card_num);
    if (!user) return InsCardRes::Not_found;
    if (user->get_is_blocked()) return InsCardRes::CardBlocked;

    session.user = std::move(user);
    session.fsm.converse(Events::Insert_card);
    return InsCardRes::Accepted;
}

PINCheck AuthRules::enterPIN(const std::string& pin){
    if (!session.user) throw std::logic_error("Карта не вставлена");

    std::optional<User> user = users.findUserbyId(session.user->get_id());

}

void AuthRules::ejectCard(){

}

changePIN AuthRules::changePinres(const std::string& Old_pin, const std::string& New_pin){
    session.fsm.converse(Events::Eject_card);
    session.user.reset();
}

bool AuthRules::adminLogin(const std::string& pass){

}

void AuthRules::adminLogout(){

}

bool AuthRules::checkAdminPass(const std::string& defaultpass){

}
