#pragma once
#define NOGDI
#define NOUSER
#define NOMINMAX
#include <winsock2.h>
#include <mutex>

class P2PClient {
private:
    SOCKET listenSocket;
    SOCKET peerSocket;
    bool isServerMode;
    std::mutex sendMutex;

public:
    P2PClient() : listenSocket(INVALID_SOCKET), peerSocket(INVALID_SOCKET), isServerMode(false) {}

    ~P2PClient() {
        CloseAll();
        WSACleanup();
    }

    bool StartAsServer(int port);

    bool ConnectToPeer(const std::string& ip, int port);

    bool SendMessage(const std::string& message);

    std::string ReceiveMessage();

    virtual void StartReceiver() = 0;

    void CloseAll();
};