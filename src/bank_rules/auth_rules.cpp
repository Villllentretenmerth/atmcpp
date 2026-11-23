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
    if (!session.user) throw std::logic_error("Карта не вставлена\n");

    std::optional<User> user = users.findUserbyId(session.user->get_id());
    if (!user) throw std::logic_error("Пользователь не найден\n");

    if (user->get_is_blocked()){
        session.user = user;
        session.fsm.converse(Events::Attempts_over);
        return {PinRes::CardBlocked, 0};
    }

    if (hasher.verify(pin, user->get_pin_in_hash())) {
        if (user->get_failed_attempts() > 0) {
            user->reset_failed_attempts();
            users.saveSecurityState(*user);
        }
        session.user = user;
        session.fsm.converse(Events::PIN_correct);
        return {PinRes::Accepted, user->get_attempts_left()};
    }

    const bool blocked = user->register_fail_attempt();
    users.saveSecurityState(*user);
    session.user = user;
    if (blocked) {
        session.fsm.converse(Events::Attempts_over);
        return {PinRes::CardBlocked, 0};
    }
    session.fsm.converse(Events::PIN_incorrect);
    return {PinRes::WrongPIN, user->get_attempts_left()};
}

void AuthRules::ejectCard(){
    session.fsm.converse(Events::Eject_card);
    session.user.reset();
}

changePIN AuthRules::changePinres(const std::string& Old_pin, const std::string& New_pin){
    if(!session.isAuth()) throw std::logic_error("Пользователь не авторизован\n");
    if (!hasher.verify(Old_pin, session.user->get_pin_in_hash())) return changePIN::WrongOldPIN;
    if (!User::isValidPin(New_pin)) return changePIN::InvalidNewPIN;

    const std::string newHash = hasher.hash(New_pin);
    users.updatePINhash(newHash, session.user->get_id());
    session.user->setPINhash(newHash);
    return changePIN::Accepted;
}

bool AuthRules::adminLogin(const std::string& pass){
    const std::optional<std::string> stored = admin.AdminPassHash();
    if (!stored || !hasher.verify(pass, *stored)) return false;
    session.fsm.converse(Events::Admin_login);
    return true;
}

void AuthRules::adminLogout(){
    session.fsm.converse(Events::Admin_logout);
}

bool AuthRules::checkAdminPass(const std::string& defaultpass){
    if (admin.AdminPassHash()) return false;
    admin.setAdminPass(hasher.hash(defaultpass));
    return true;
}
