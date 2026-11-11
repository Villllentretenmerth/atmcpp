create table if not exists users(
	id integer not null primary key,
	full_name text not null,
	card_number char(16) not null unique,
	pin_hash text not null,
	failed_attempts integer not null default 0,
	is_blocked bool not null default false
);

create table if not exists accounts(
	id integer not null primary key,
	uid integer not null references users(id),
	balance bigint not null default 0 check (balance >= 0)
);

create table if not exists operations(
	id integer not null primary key,
	acc_id integer not null references accounts(id),
	type text not null,
	amount bigint not null check (amount >= 0),
	created_at timestamptz not null default now()
);

create table if not exists admin(
	id int not null primary key check (id = 1),
	password_hash text not null
);

