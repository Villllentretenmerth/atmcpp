#pragma once

#include <string>

class User {
	long long id;
	std::string full_name;
	std::string card_number;
	std::string pin_in_hash;
	int cnt_failed_attempts;
	bool is_blocked;

public:
	static const int num_of_max_fail_attemps = 3;

	User(long long id, std::string full_name, std::string card_number,
		std::string pin_in_hash, int cnt_failed_attempts, bool is_blocked) : 
		id(id),
		full_name(std::move(full_name)),
		card_number(std::move(card_number)),
		pin_in_hash(std::move(pin_in_hash)),
		cnt_failed_attempts(cnt_failed_attempts),
		is_blocked(is_blocked) {}

	long long get_id() const{ return id; }
	const std::string& get_full_name() const { return full_name; }
	const std::string& get_card_number() const { return card_number; }
	const std::string& get_pin_in_hash() const { return pin_in_hash; }
	int get_failed_attempts() const { return cnt_failed_attempts; }
	bool get_is_blocked() const { return is_blocked; }
	int get_attempts_left() const;

	bool register_fail_attempt();
	void reset_failed_attempts();
	void unblock();
	void setPINhash(std::string pin_in_hash);

	std::string maskedCard() const;

	static bool isValidCardNumber(const std::string& s);
	static bool isValidPin(const std::string& s);
};