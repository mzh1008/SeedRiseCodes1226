#include "SeedRiseAdmin.h"
#include "SocketClient.h"

#include <QTableView>
#include <QStandardItemModel>

#include <QMessageBox>
#include <Qstring>

#include <iostream>
#include <string>

#include <winsock2.h>
#include <ws2tcpip.h>


SeedRiseAdmin::SeedRiseAdmin(QWidget *parent)
    : QMainWindow(parent)
{
    ui.setupUi(this);
    InitWindow();
}

SeedRiseAdmin::~SeedRiseAdmin()
{}


// 从服务器获取存档列表的辅助函数
std::string getArchivesFromServer()
{
    // 初始化Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        return "Error: WSAStartup failed";
    }

    // 创建socket
    SOCKET client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket == INVALID_SOCKET) {
        WSACleanup();
        return "Error: Socket creation failed";
    }

    // 连接服务器
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(23456);
    if (inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr) <= 0) {
        closesocket(client_socket);
        WSACleanup();
        return "Error: Invalid address";
    }

    if (::connect(client_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        closesocket(client_socket);
        WSACleanup();
        return "Error: Connection failed";
    }

    // 发送GetArchives请求
    std::string message = "GetArchives";
    if (send(client_socket, message.c_str(), message.length(), 0) == SOCKET_ERROR) {
        closesocket(client_socket);
        WSACleanup();
        return "Error: Send failed";
    }

    // 接收服务器回复
    char buffer[4096] = { 0 };
    int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
    std::string response;

    if (bytes_received > 0) {
        response = buffer;
    }
    else {
        response = "Error: Receive failed";
    }

    // 清理
    closesocket(client_socket);
    WSACleanup();

    return response;
}


void SeedRiseAdmin::InitWindow() {
    Set_Server_Ip("127.0.0.1");
    std::string Info = Socket_Send("Get");
    if (Info == "NULL") {
        return;
    }
    QStandardItemModel* model = new QStandardItemModel();
    model->setHorizontalHeaderLabels({ QStringLiteral("用户名"), QStringLiteral("作品数量"), QStringLiteral("注册时间(UTC时间)") });
    int x = 0, y = 0;
    while (Info.size() > 1) {
        y = 0;

        std::string current_info = Info.substr(0, Info.find("!"));
        Info = Info.substr(Info.find("!") + 1);
        while (!current_info.empty()) {
            std::string current_str = current_info.substr(0, current_info.find("|"));
            current_info = current_info.substr(current_info.find("|") + 1);
            model->setItem(x, y, new QStandardItem(QString::fromLocal8Bit(current_str.c_str()) ));
            y++;
        }
        x++;
    }
    
    ui.lcdNumber->display(x);
    ui.tableView->setModel(model);
    ui.tableView->setColumnWidth(2, 250);
    std::string archives_info = getArchivesFromServer();
    QStandardItemModel* model2 = new QStandardItemModel();
    model2->setHorizontalHeaderLabels({ QStringLiteral("存档名"), QStringLiteral("作者") });
    // 解析服务器返回的存档信息
    size_t pos = 0;
    x = 0;
    std::string delimiter = ";";
    while ((pos = archives_info.find(delimiter)) != std::string::npos) {
        std::string archive = archives_info.substr(0, pos);
        
        // 解析用户名和文件名
        size_t slash_pos = archive.find("/");
        if (slash_pos != std::string::npos) {
            std::string author = archive.substr(0, slash_pos);
            std::string filename = archive.substr(slash_pos + 1);
            model2->setItem(x, 0, new QStandardItem(QString::fromLocal8Bit(filename.c_str())));
            model2->setItem(x, 1, new QStandardItem(QString::fromLocal8Bit(author.c_str())));
        }
        x++;
        archives_info.erase(0, pos + delimiter.length());
    }
    ui.tableView_2->setModel(model2);
    ui.tableView_2->setColumnWidth(0, 350);
}

void SeedRiseAdmin::on_pushButton_clicked()
{
    QString username1 = ui.Text_username->text();
    QString password1 = ui.Text_password->text();
    QMessageBox msgBox;
    msgBox.setWindowTitle(QStringLiteral("确认？"));
    msgBox.setText(QStringLiteral("即将注册\n 用户名: ") + username1 + QStringLiteral("\n 密码：") + password1);
    msgBox.setInformativeText(QStringLiteral("您想要添加这个用户吗？"));
    msgBox.setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
    msgBox.setDefaultButton(QMessageBox::Cancel);
    int ret = msgBox.exec();
    if (ret == QMessageBox::Ok) {

        Set_Server_Ip("127.0.0.1");
        std::string Info = Socket_Send("New|" + username1.toStdString() + "|" + password1.toStdString());
        if (Info == "OK!") {
            SeedRiseAdmin::InitWindow();
            QMessageBox msgBox2;
            msgBox2.setWindowTitle(QStringLiteral("完成"));
            msgBox2.setText(QStringLiteral("已注册\n 用户名: ") + username1 + QStringLiteral("\n 密码：") + password1);
            msgBox2.setStandardButtons(QMessageBox::Ok);
            msgBox2.exec();
        }
        else {
            SeedRiseAdmin::InitWindow();
            QMessageBox msgBox2;
            msgBox2.setWindowTitle(QStringLiteral("注册"));
            if (Info == "") {
                Info = "服务器连接失败！";
            }
            msgBox2.setText( QStringLiteral( "服务器端返回: \n" ) + QString::fromLocal8Bit( Info.c_str() ) );
            msgBox2.setStandardButtons(QMessageBox::Ok);
            msgBox2.exec();
        }

    }

}


void SeedRiseAdmin::on_pushButton_2_clicked()
{
    SeedRiseAdmin::InitWindow();
}