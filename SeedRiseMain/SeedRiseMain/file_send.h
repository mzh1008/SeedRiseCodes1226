#pragma once
#include<iostream>

bool send_file(std::string IP, std::string path, std::string username);
bool download_file(std::string IP, std::string filename, std::string username, std::string save_path);
