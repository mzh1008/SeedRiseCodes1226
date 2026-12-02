#include <file_send.h>
#include <stdio.h>
#include <stdlib.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <filesystem>
#include <iostream>
#include <string>
#pragma comment(lib, "ws2_32.lib")
#define BUF_SIZE 1024
bool send_file_name(std::string IP, std::string path, std::string username) {
	// 发送文件名
	// 初始化Winsock
	WSADATA wsaData;
	WSAStartup(MAKEWORD(2, 2), &wsaData);

	// 创建socket
	SOCKET client_socket = socket(AF_INET, SOCK_STREAM, 0);

	// 连接服务器
	sockaddr_in server_addr{};
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(23456);
	inet_pton(AF_INET, IP.c_str(), &server_addr.sin_addr);

	if (connect(client_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
		return false;
	}

	// 发送数据
	std::string message = "Filename|" + username + "/" + std::filesystem::path(path).filename().string();
	send(client_socket, message.c_str(), message.length(), 0);

	// 接收回复
	char buffer[1024] = { 0 };
	recv(client_socket, buffer, sizeof(buffer), 0);
	// 清理
	closesocket(client_socket);
	WSACleanup();
	return true;
}

bool send_file(std::string IP, std::string path, std::string username) {
	if (!send_file_name(IP, path, username)) {
		return false;
	}

	// 发送文件
	// 初始化Winsock
	WSADATA wsaData;
	WSAStartup(MAKEWORD(2, 2), &wsaData);

	// 创建socket
	SOCKET client_socket = socket(AF_INET, SOCK_STREAM, 0);

	// 连接服务器
	sockaddr_in server_addr{};
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(23456);
	inet_pton(AF_INET, IP.c_str(), &server_addr.sin_addr);

	if (connect(client_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
		return false;
	}

	// 发送数据
	FILE* fp;
	fopen_s(&fp, path.c_str(), "rb");
	int bytesSend;
	char buffer[BUF_SIZE] = { 0 };
	while ((bytesSend = fread(buffer, 1, sizeof(buffer) - 1, fp) > 0)) {
		send(client_socket, buffer, sizeof(buffer) - 1, 0);
	}
	fclose(fp);
	// 清理
	closesocket(client_socket);
	WSACleanup();

	return true;
}

bool download_file(std::string IP, std::string filename, std::string username, std::string save_path) {
	// 初始化Winsock
	WSADATA wsaData;
	WSAStartup(MAKEWORD(2, 2), &wsaData);
	// 创建socket
	SOCKET client_socket = socket(AF_INET, SOCK_STREAM, 0);
	// 连接服务器
	sockaddr_in server_addr{};
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(23456);
	inet_pton(AF_INET, IP.c_str(), &server_addr.sin_addr);
	if (connect(client_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
		std::cerr << "Connection failed!" << std::endl;
		closesocket(client_socket);
		WSACleanup();
		return false;
	}
	// 发送下载请求
	std::string message = "Download|" + username + "/" + filename;
	if (send(client_socket, message.c_str(), message.length(), 0) == SOCKET_ERROR) {
		std::cerr << "Send failed!" << std::endl;
		closesocket(client_socket);
		WSACleanup();
		return false;
	}
	char buffer[BUF_SIZE] = { 0 };
	// 创建保存路径
	std::filesystem::path save_dir(save_path);
	if (!std::filesystem::exists(save_dir)) {
		if (!std::filesystem::create_directories(save_dir)) {
			std::cerr << "Cannot create save directory!" << std::endl;
			closesocket(client_socket);
			WSACleanup();
			return false;
		}
	}
	// 构建完整保存路径
	std::string full_save_path = save_path + "/" + filename;
	// 打开文件准备写入
	FILE* fp;
	errno_t err = fopen_s(&fp, full_save_path.c_str(), "wb");
	if (err != 0) {
		std::cerr << "Cannot open file for writing!" << std::endl;
		closesocket(client_socket);
		WSACleanup();
		return false;
	}
	// 接收文件内容
	int bytes_received = 0;
	std::cout << "Downloading file: " << filename << "..." << std::endl;
	while ((bytes_received = recv(client_socket, buffer, sizeof(buffer), 0)) > 0) {
		if (fwrite(buffer, 1, bytes_received, fp) != bytes_received) {
			std::cerr << "Write file failed!" << std::endl;
			fclose(fp);
			closesocket(client_socket);
			WSACleanup();
			return false;
		}
	}
	// 检查是否正常接收完成
	if (bytes_received == SOCKET_ERROR) {
		std::cerr << "Download failed!" << std::endl;
		fclose(fp);
		closesocket(client_socket);
		WSACleanup();
		return false;
	}
	// 清理资源
	fclose(fp);
	closesocket(client_socket);
	WSACleanup();
	return true;
}