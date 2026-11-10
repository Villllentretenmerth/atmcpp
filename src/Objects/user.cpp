#include "user.h"
#include <algorithm>
#include <utility>

int User::get_attempts_left() const { return std::max(num_of_max_fail_attemps - cnt_failed_attempts, 0); }

bool User::register_fail_attempt() {
	cnt_failed_attempts++;
	if (cnt_failed_attempts >= num_of_max_fail_attemps) {
		is_blocked = 1;
	}
	return is_blocked;
}

void User::reset_failed_attempts() {
	cnt_failed_attempts = 0;
}

void User::unblock() {
	is_blocked = 0;
	cnt_failed_attempts = 0;
}

void User::setPINhash(std::string pin_in_hash) {
	pin_in_hash = std::move(pin_in_hash); 
}

std::string User::maskedCard() const {
    return "**** **** **** " + (card_number.size() >= 4 ? card_number.substr(card_number.size() - 4) : card_number);
}

static bool allDigits(const std::string& s) {
    return std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c); });
}

bool User::isValidCardNumber(const std::string& s) { return s.size() == 16 && allDigits(s); }

bool User::isValidPin(const std::string& s) { return s.size() == 4 && allDigits(s); }