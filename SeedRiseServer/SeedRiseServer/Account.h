#pragma once
#ifndef ACCOUNT_H
#define ACCOUNT_H
#include<iostream>
bool create_new_user(std::string username, std::string password);
bool check_login(std::string username, std::string password);
std::string get_all_users();
#endif