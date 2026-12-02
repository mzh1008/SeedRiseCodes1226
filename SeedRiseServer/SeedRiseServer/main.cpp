#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include "Account.h"
#include <thread>
#include <filesystem>
#include "sqlite3.h"
#pragma comment(lib, "ws2_32.lib")
#define BUF_SIZE 1024

std::string future_file_name;
void Process_Account() {
    // 初始化Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed\n";
        return;
    }

    // 创建socket
    SOCKET server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET) {
        std::cerr << "Socket creation failed\n";
        WSACleanup();
        return;
    }

    // 绑定地址
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(12345);

    if (bind(server_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        std::cerr << "Bind failed\n";
        closesocket(server_socket);
        WSACleanup();
        return;
    }

    // 监听
    if (listen(server_socket, 5) == SOCKET_ERROR) {
        std::cerr << "Listen failed\n";
        closesocket(server_socket);
        WSACleanup();
        return;
    }

    std::cout << "Account Server started on port 12345.\n";

    while (true) {
        sockaddr_in client_addr{};
        int client_len = sizeof(client_addr);
        SOCKET client_socket = accept(server_socket, (sockaddr*)&client_addr, &client_len);

        if (client_socket == INVALID_SOCKET) {
            std::cerr << "Accept failed\n";
            continue;
        }

        std::cout << "Client connected.\n";

        char buffer[1024];
        while (true) {
            memset(buffer, 0, sizeof(buffer));

            // 接收数据
            int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);

            // 处理数据
            if (bytes_received > 0) {
                std::cout << "Received: " << buffer << std::endl;
                std::string request = buffer;
                // 处理注册请求
                if (request.substr(0, 3) == "New") {
                    int pos1 = request.find("|");
                    int pos2 = request.find("|", pos1 + 1);
                    std::string u_name = request.substr(pos1 + 1, pos2 - pos1 - 1);
                    std::string u_password = request.substr(pos2 + 1, request.size() - pos2);
                    std::cout << "Create User:" << u_name << "|" << u_password << std::endl;
                    if (create_new_user(u_name, u_password)) {
                        std::string reply = "OK!";
                        send(client_socket, reply.c_str(), reply.length(), 0);
                        std::cout << u_name + " Registered." << std::endl;
                    }
                    else {
                        std::string reply = "注册失败！\nServer got: ";
                        reply += buffer;
                        send(client_socket, reply.c_str(), reply.length(), 0);
                    }
                }

                // 处理获取用户请求
                if (request.substr(0, 3) == "Get") {
                    std::string reply = get_all_users();
                    send(client_socket, reply.c_str(), reply.length(), 0);
                }

                // 处理登录请求
                if (request.substr(0, 5) == "Login") {
                    int pos1 = request.find("|");
                    int pos2 = request.find("|", pos1 + 1);
                    std::string u_name = request.substr(pos1 + 1, pos2 - pos1 - 1);
                    std::string u_password = request.substr(pos2 + 1, request.size() - pos2);
                    std::cout << "Check User Password:" << u_name << " " << u_password << std::endl;
                    if (check_login(u_name, u_password)) {
                        std::cout << "Password Accepted." << std::endl;
                        std::string reply = "Ok!";
                        send(client_socket, reply.c_str(), reply.length(), 0);
                    }
                    else {
                        std::cout << "Password Error. Deny the request." << std::endl;
                        std::string reply = "Failed!";
                        send(client_socket, reply.c_str(), reply.length(), 0);
                    }
                }
            }
            else {
                std::cout << "Client disconnected\n";
                break;
            }
        }

        closesocket(client_socket);
        std::cout << "Ready for next client...\n";
    }

    closesocket(server_socket);
    WSACleanup();
}

void Process_Files() {
    // 初始化Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed\n";
        return;
    }

    // 创建socket
    SOCKET server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET) {
        std::cerr << "Socket creation failed\n";
        WSACleanup();
        return;
    }

    // 绑定地址
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(23456);

    if (bind(server_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        std::cerr << "Bind failed\n";
        closesocket(server_socket);
        WSACleanup();
        return;
    }

    // 监听
    if (listen(server_socket, 5) == SOCKET_ERROR) {
        std::cerr << "Listen failed\n";
        closesocket(server_socket);
        WSACleanup();
        return;
    }

    std::cout << "File Server started on port 23456.\n";

    bool is_file_name = true;
    std::string newFilename;
    while (true) {
        sockaddr_in client_addr{};
        int client_len = sizeof(client_addr);
        SOCKET client_socket = accept(server_socket, (sockaddr*)&client_addr, &client_len);

        if (client_socket == INVALID_SOCKET) {
            std::cerr << "Accept failed\n";
            continue;
        }

        std::cout << "Client connected.\n";

        if (is_file_name) {
            char buffer[1024];
            memset(buffer, 0, sizeof(buffer));
            int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
            std::string request = buffer;
            // 处理获取存档列表请求
            if (request.substr(0, 12) == "GetArchives") {
                std::cout << "Get archives list request received." << std::endl;

                // 扫描所有用户目录
                std::string archives_info = "";
                sqlite3* db;
                int rc = sqlite3_open("SeedRise_Account.db", &db);

                // 使用当前目录作为基础路径
                std::filesystem::path base_path("./");
                for (const auto& user_dir : std::filesystem::directory_iterator(base_path)) {
                    if (user_dir.is_directory() && !user_dir.is_symlink()) {
                        std::string username = user_dir.path().filename().string();
                        int cnt = 0;
                        // 扫描用户目录下的所有.bmp文件
                        for (const auto& file : std::filesystem::directory_iterator(user_dir.path())) {
                            if (file.is_regular_file() && !file.is_symlink()) {
                                if (file.path().extension() == ".bmp") {
                                    cnt++;
                                    std::string filename = file.path().filename().string();
                                    archives_info += username + "/" + filename + ";";
                                }
                            }
                        }
                        if (rc == SQLITE_OK) {
                            std::string update_sql = "UPDATE users SET number_of_work = " + std::to_string(cnt) + " WHERE username = '" + username + "';";
                            int rc2 = sqlite3_exec(db, update_sql.c_str(), 0, 0, 0);
                            if (rc2 == SQLITE_OK) {
                                std::cout << "Updated number_of_work for user: " << username << " " << cnt << std::endl;
                            }
                            else {
                                std::cerr << "Database update failed: " << sqlite3_errmsg(db) << std::endl;
                            }
                        }


                    }
                }
                sqlite3_close(db);

                // 发送存档信息
                if (archives_info.empty()) {
                    archives_info = "NoArchives!";
                    std::cout << "No archives found." << std::endl;
                }
                else {
                    std::cout << "Found archives: " << archives_info << std::endl;
                }

                if (send(client_socket, archives_info.c_str(), archives_info.length(), 0) == SOCKET_ERROR) {
                    std::cerr << "Send failed: " << WSAGetLastError() << std::endl;
                }

                closesocket(client_socket);
                std::cout << "Ready for next client...\n";
            }
            // 处理下载请求
            else if (request.substr(0, 8) == "Download") {
                int pos1 = request.find("|");
                std::string filename = request.substr(pos1 + 1, request.size() - pos1);
                std::cout << "Download request for: " << filename << std::endl;
                std::string filepath = "./" + filename;
                FILE* fp = nullptr;
                errno_t err;
                err = fopen_s(&fp, filepath.c_str(), "rb");
                if (err == 0) {
                    char file_buffer[BUF_SIZE];
                    int bytes_read;
                    std::uintmax_t bytes_sent = 0;
                    while ((bytes_read = fread(file_buffer, 1, sizeof(file_buffer), fp)) > 0) {
                        int bytes_sent_now = send(client_socket, file_buffer, bytes_read, 0);
                        if (bytes_sent_now > 0) {
                            bytes_sent += bytes_sent_now;
                        }
                        else {
                            std::cerr << "Send error during file transfer: " << WSAGetLastError() << std::endl;
                            break;
                        }
                    }
                    fclose(fp);
                    closesocket(client_socket);
                    std::cout << "Ready for next client...\n";
                }
            }
            // 处理上传的文件名
            else if (request.substr(0, 8) == "Filename") {
                int pos1 = request.find("|");
                newFilename = request.substr(pos1 + 1, request.size() - pos1);
                std::cout << "Receive Filename:" << newFilename << std::endl;

                std::string reply = "Ok!";
                send(client_socket, reply.c_str(), reply.length(), 0);
                closesocket(client_socket);
                std::cout << "Ready for next client...\n";
                is_file_name = false;
            }
        }
        else {
            // 接收文件内容
            is_file_name = true;
            std::filesystem::path path1("./" + newFilename);
            std::filesystem::path dirpath = path1.parent_path();
            if (!std::filesystem::exists(dirpath)) {
                std::filesystem::create_directory(dirpath);
            }

            FILE* fp = nullptr;
            errno_t err;
            err = fopen_s(&fp, ("./" + newFilename).c_str(), "wb");
            char buffer[1024];
            memset(buffer, 0, sizeof(buffer));
            // 接收文件
            if (err != 0) {
                std::cout << "File Cannot Open." << std::endl;
                std::string reply = "Failed!";
                send(client_socket, reply.c_str(), reply.length(), 0);
                std::cout << "./" + newFilename << " Failed." << std::endl;
                closesocket(client_socket);
                std::cout << "Ready for next client...\n";
            }
            else {
                int bytesReceived;
                while (((bytesReceived = recv(client_socket, buffer, sizeof(buffer) - 1, 0)) > 0)) {
                    fwrite(buffer, 1, bytesReceived, fp);
                }
                std::string reply = "Ok!";
                send(client_socket, reply.c_str(), reply.length(), 0);
                std::cout << newFilename << " Finished." << std::endl;
                fclose(fp);

                if (newFilename.ends_with("bmp")) {
                    std::thread t([newFilename] {
                        std::this_thread::sleep_for(std::chrono::milliseconds(500));
                        std::cout << "Executing AI Picture_analysis..." << std::endl;
                        system((std::string("Picture_analysis.exe ./") + newFilename).c_str());
                        });
                    t.detach();
                    std::cout << "AI Picture_analysis Finished." << std::endl;
                }
                // 更新用户的作品数量
                // 解析用户名
                size_t slash_pos = newFilename.find('/');
                if (slash_pos != std::string::npos) {
                    std::string username = newFilename.substr(0, slash_pos);
                    // 连接数据库
                    sqlite3* db;
                    int rc = sqlite3_open("SeedRise_Account.db", &db);
                    if (rc == SQLITE_OK) {
                        // 更新number_of_work字段
                        int cnt = 0;
                        std::filesystem::path user_dir("./" + username);
                        for (const auto& file : std::filesystem::directory_iterator(user_dir)) {
                            if (file.is_regular_file() && !file.is_symlink()) {
                                if (file.path().extension() == ".bmp") {
                                    cnt++;
                                }
                            }
                        }
                        std::string update_sql = "UPDATE users SET number_of_work = " + std::to_string(cnt) + " WHERE username = '" + username + "';";
                        rc = sqlite3_exec(db, update_sql.c_str(), 0, 0, 0);
                        if (rc == SQLITE_OK) {
                            std::cout << "Updated number_of_work for user: " << username << " " << cnt << std::endl;
                        }
                        else {
                            std::cerr << "Database update failed: " << sqlite3_errmsg(db) << std::endl;
                        }
                        sqlite3_close(db);
                    }
                    else {
                        std::cerr << "Database connection failed: " << sqlite3_errmsg(db) << std::endl;
                    }
                }

                closesocket(client_socket);
                std::cout << "Ready for next client...\n";
            }

        }
    }

    closesocket(server_socket);
    WSACleanup();
}


int main() {
    std::thread t1(Process_Account);
    std::thread t2(Process_Files);
    t1.join();
    t2.join();
    return 0;
}
