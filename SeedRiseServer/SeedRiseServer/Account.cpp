#include"Account.h"
#include"sqlite3.h"
#include<iostream>
#include<cstring>

std::string result = "";
std::string result_for_compare_password = "";

// 回调函数
// 回调函数被调用的次数 = 查询结果的行数
// argc: 列数
// argv: 每列的值
// azColName: 每列的列名

int callback(void* data, int argc, char** argv, char** azColName) {
	int i;
	for (i = 0; i < argc; i++) {
		if (std::string(azColName[i]).substr(0,8) != "password" && std::string(azColName[i]).substr(0, 8) != "id") {
			result = result + std::string(argv[i]) + "|";
		}
	}
	result = result + "!";
	return 0;
}

int callback_for_compare_password(void* data, int argc, char** argv, char** azColName) {
	int i;
	for (i = 0; i < argc; i++) {
		if (std::string(azColName[i]).substr(0, 8) == "password") {
			result_for_compare_password = std::string(argv[i]);
		}
	}
	return 0;
}

bool create_new_user(std::string username, std::string password) {
	int rc; //return code
	sqlite3* db;
	rc = sqlite3_open("SeedRise_Account.db", &db);
	if (rc) {
		std::cout << "Open database Error!" << std::endl;
		return false;
	}
	rc = sqlite3_exec(db, "CREATE TABLE IF NOT EXISTS users (id INTEGER PRIMARY KEY, username TEXT NOT NULL UNIQUE, password TEXT NOT NULL, number_of_work INTEGER, created_at DATETIME DEFAULT CURRENT_TIMESTAMP);", 0, 0, 0);
	rc = sqlite3_exec(db, (std::string("INSERT INTO users (username, password, number_of_work) VALUES ('") + username + "', '" + password + "', '" + "0" + std::string("');")).c_str(), 0, 0, 0);
	if (rc != SQLITE_OK) {
		std::cout << "Create User Error!" << std::endl;
		return false;
	}
	return true;
}

std::string get_all_users() {
	result = "";
	int rc; //return code
	sqlite3* db;
	rc = sqlite3_open("SeedRise_Account.db", &db);
	if (rc) {
		std::cout << "Open database Error!" << std::endl;
		return "NULL";
	}
	rc = sqlite3_exec(db, "SELECT * FROM users", callback, 0, 0);
	if (rc != SQLITE_OK) {
		std::cout << "Get User Infomation Error!" << std::endl;
		return "NULL";
	}
	return result;
}

bool check_login(std::string username, std::string password) {
	result_for_compare_password = "";
	int rc; //return code
	sqlite3* db;
	rc = sqlite3_open("SeedRise_Account.db", &db);
	if (rc) {
		std::cout << "Open database Error!" << std::endl;
		return false;
	}
	rc = sqlite3_exec(db, (std::string("select * from users where username = '") + username + "'").c_str(), callback_for_compare_password, 0, 0);
	if (rc != SQLITE_OK) {
		std::cout << "Check User Error!" << std::endl;
		return false;
	}
	if (result_for_compare_password == password) return true;
	return false;
}