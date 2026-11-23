#include "bank_rules/admin_service.h"

CreateUserOutcome AdminService::createUser(const std::string& fullName, const std::string& cardNumber,
                                           const std::string& pin) {
    if (fullName.empty()) return {CreateUserResult::InvalidName};
    if (!User::isValidCardNumber(cardNumber)) return {CreateUserResult::InvalidCardNumber};
    if (!User::isValidPin(pin)) return {CreateUserResult::InvalidPin};
    if (users.findUserbyCard(cardNumber)) return {CreateUserResult::CardAlreadyExists};

    const long long userId = users.createUser(cardNumber, fullName, hasher.hash(pin));
    const long long accountId = accounts.createAccount(userId);
    return {CreateUserResult::Success, userId, accountId};
}

std::optional<long long> AdminService::openAccount(long long userId) {
    if (!users.findUserbyId(userId)) return std::nullopt;
    return accounts.createAccount(userId);
}

std::vector<User> AdminService::get_users() {
    return users.findAllUsers();
}

std::vector<Account> AdminService::accountsOf(long long userId) {
    return accounts.AccountOfUser(userId);
}

bool AdminService::unblockUser(long long userId) {
    std::optional<User> user = users.findUserbyId(userId);
    if (!user) return false;
    user->unblock();
    users.saveSecurityState(*user);
    return true;
}

bool AdminService::changeAdminPassword(const std::string& newPassword) {
    if (newPassword.size() < 4) return false;
    admin.setAdminPass(hasher.hash(newPassword));
    return true;
}