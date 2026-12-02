// client_to_client.cpp
#define NOGDI
#define NOUSER
#define NOMINMAX
#include "PlayerConnect.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <thread>
#include <mutex>
#pragma comment(lib, "ws2_32.lib")

bool P2PClient::StartAsServer(int port) {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        return false;
    }

    listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket == INVALID_SOCKET) {
        return false;
    }

    int on = 1; // 开启TCP_NODELAY
    int result = setsockopt(listenSocket, IPPROTO_TCP, TCP_NODELAY, (char*) & on, sizeof(on));

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);

    if (bind(listenSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        closesocket(listenSocket);
        return false;
    }

    if (listen(listenSocket, 1) == SOCKET_ERROR) {
        closesocket(listenSocket);
        return false;
    }

    isServerMode = true;
    std::cout << "Waiting for peer connection on port " << port << "...\n";

    // 接受连接
    sockaddr_in clientAddr;
    int clientAddrLen = sizeof(clientAddr);
    peerSocket = accept(listenSocket, (sockaddr*)&clientAddr, &clientAddrLen);
    if (peerSocket == INVALID_SOCKET) {
        closesocket(listenSocket);
        return false;
    }

    char ipStr[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(clientAddr.sin_addr), ipStr, INET_ADDRSTRLEN);
    std::cout << "Peer connected from " << ipStr
        << ":" << ntohs(clientAddr.sin_port) << std::endl;

    closesocket(listenSocket);
    return true;
}

bool P2PClient::ConnectToPeer(const std::string& ip, int port) {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        return false;
    }

    peerSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (peerSocket == INVALID_SOCKET) {
        return false;
    }

    int on = 1; // 开启TCP_NODELAY
    int result = setsockopt(listenSocket, IPPROTO_TCP, TCP_NODELAY, (char*)&on, sizeof(on));


    sockaddr_in peerAddr;
    peerAddr.sin_family = AF_INET;
    peerAddr.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &peerAddr.sin_addr);

    if (connect(peerSocket, (sockaddr*)&peerAddr, sizeof(peerAddr)) == SOCKET_ERROR) {
        closesocket(peerSocket);
        return false;
    }

    std::cout << "Connected to peer at " << ip << ":" << port << std::endl;
    return true;
}

bool P2PClient::SendMessage(const std::string& message) {
    std::lock_guard<std::mutex> lock(sendMutex);

    if (peerSocket == INVALID_SOCKET) {
        return false;
    }

    int bytesSent = send(peerSocket, message.c_str(), message.length(), 0);
    return bytesSent != SOCKET_ERROR;
}

std::string P2PClient::ReceiveMessage() {
    char buffer[1024];
    int bytesReceived = recv(peerSocket, buffer, sizeof(buffer) - 1, 0);

    if (bytesReceived > 0) {
        buffer[bytesReceived] = '\0';
        return std::string(buffer);
    }

    return "";
}

void P2PClient::CloseAll() {
    if (peerSocket != INVALID_SOCKET) {
        shutdown(peerSocket, SD_BOTH);
        closesocket(peerSocket);
    }
    if (listenSocket != INVALID_SOCKET) {
        closesocket(listenSocket);
    }
}

void Receive_sync_canvas( void(*pfunc)(void) ) {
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
    server_addr.sin_port = htons(10000);

    bind(server_socket, (sockaddr*)&server_addr, sizeof(server_addr));
    listen(server_socket, 5);

    while (true) {
        sockaddr_in client_addr{};
        int client_len = sizeof(client_addr);
        SOCKET client_socket = accept(server_socket, (sockaddr*)&client_addr, &client_len);
        
        FILE* fp = nullptr;
        errno_t err;
        err = fopen_s(&fp, "./tmp_receive.SeedRiseCanvas", "wb");
        if (err != 0) {
            closesocket(client_socket);
            continue;
        }
        char buffer[1024];
        memset(buffer, 0, sizeof(buffer));
        int bytesReceived;
        while (((bytesReceived = recv(client_socket, buffer, sizeof(buffer) - 1, 0)) > 0)) {
            //std::cout << bytesReceived << std::endl;
            fwrite(buffer, 1, bytesReceived, fp);
        }
        fclose(fp);
        closesocket(client_socket);
        std::cout << "./tmp_receive.SeedRiseCanvas" << " Finished." << std::endl;
        remove("./tmp_for_load.SeedRiseCanvas");
        rename("./tmp_receive.SeedRiseCanvas", "./tmp_for_load.SeedRiseCanvas");
        pfunc();
    }
    closesocket(server_socket);
    WSACleanup();

}

void Send_sync_canvas(std::string IP) {
    //"tmp.SeedRiseCanvas"
    // 
    // 初始化Winsock
    std::string path = "./tmp_send.SeedRiseCanvas";
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    // 创建socket
    SOCKET client_socket = socket(AF_INET, SOCK_STREAM, 0);

    // 连接服务器
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(10000);
    inet_pton(AF_INET, IP.c_str(), &server_addr.sin_addr);

    if (connect(client_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        return;
    }
    std::cout << "Ready to send." << std::endl;

    // 发送数据
    FILE* fp;
    fopen_s(&fp, path.c_str(), "rb");
    int bytesSend;
    char buffer[1024] = { 0 };
    while ((bytesSend = fread(buffer, 1, sizeof(buffer) - 1, fp) > 0)) {
        send(client_socket, buffer, sizeof(buffer) - 1, 0);
    }
    std::cout << "Send file Finished." << std::endl;
    fclose(fp);
    // 清理
    closesocket(client_socket);
    WSACleanup();
}