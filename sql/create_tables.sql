--DROP TABLE IF EXISTS operations, accounts, admin, users;

create table if not exists users(
	id bigint generated always as identity primary key,
	full_name text not null,
	card_number char(16) not null unique,
	pin_hash text not null,
	failed_attempts integer not null default 0,
	is_blocked bool not null default false
);

create table if not exists accounts(
	id bigint generated always as identity primary key,
	uid bigint not null references users(id),
	balance bigint not null default 0 check (balance >= 0)
);

create table if not exists operations(
	id bigint generated always as identity primary key,
	acc_id bigint not null references accounts(id),
	type text not null check (type in ('deposit', 'withdraw')),
	amount bigint not null check (amount >= 0),
	created_at timestamptz not null default now()
);

create table if not exists admin(
	id bigint not null primary key default 1 check (id = 1),
	password_hash text not null
);

