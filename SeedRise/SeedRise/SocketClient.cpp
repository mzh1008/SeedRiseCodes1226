#include <iostream>
#include "SocketClient.h"
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

std::string serverIP;

void Set_Server_Ip(std::string IP) {
    serverIP = IP;
}

std::string Socket_Send(std::string Content) {
    // 初始化Winsock
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    // 创建socket
    SOCKET client_socket = socket(AF_INET, SOCK_STREAM, 0);

    // 连接服务器
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(12345);
    inet_pton(AF_INET, serverIP.c_str(), &server_addr.sin_addr);

    connect(client_socket, (sockaddr*)&server_addr, sizeof(server_addr));

    // 发送数据
    std::string message = Content;
    send(client_socket, message.c_str(), message.length(), 0);

    // 接收回复
    char buffer[1024] = { 0 };
    recv(client_socket, buffer, sizeof(buffer), 0);

    // 清理
    closesocket(client_socket);
    WSACleanup();
    
    return buffer;
}