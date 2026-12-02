#include "DownloadCanvas.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <QMessageBox>
#include <QDateTime>
#include <vector>
#include <filesystem>
#include <thread>
#include <QtConcurrent/QtConcurrent>
#include <file_send.h>
#pragma comment(lib, "ws2_32.lib")

DownloadCanvas::DownloadCanvas(QWidget* parent)
    : QMainWindow(parent)
    , m_current_archive_index(0)
{
    ui.setupUi(this);
    setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint);
    setFixedSize(this->width(), this->height());
}

DownloadCanvas::~DownloadCanvas()
{
}

void DownloadCanvas::InitWindow(std::string username)
{
    m_username = username;
    ui.textEdit->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff); // 隐藏垂直滚动条
    ui.textEdit->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff); // 隐藏水平滚动条
    ui.textEdit->setReadOnly(true);
    loadAvailableArchives();
    updateCanvasPreview();
}

// 从服务器获取存档列表的辅助函数
std::string DownloadCanvas::getArchivesFromServer()
{
    // 初始化Winsock
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
    // 创建socket
    SOCKET client_socket = socket(AF_INET, SOCK_STREAM, 0);
    // 连接服务器
    sockaddr_in server_addr{};                                          //创建服务器地址结构
    server_addr.sin_family = AF_INET;                                   //IPv4
    server_addr.sin_port = htons(23456);                                //端口号
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);       //设置IP地址
    if (::connect(client_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        closesocket(client_socket);
        WSACleanup();
        return "Error: Connection failed";
    }
    std::string message = "GetArchives";
    send(client_socket, message.c_str(), message.length(), 0);
    char buffer[4096] = { 0 };
    int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
    std::string response = buffer;
    // 清理
    closesocket(client_socket);
    WSACleanup();
    return response;
}

void DownloadCanvas::loadAvailableArchives() {
    m_available_archives.clear();
    m_archive_authors.clear();
    // 调用函数从服务器获取所有可用的存档列表
    std::string archives_info = getArchivesFromServer();
    if (archives_info == "NoArchives!") {
        // 如果没有可用存档，清空当前显示
        m_current_archive_index = 0;
        ui.label_Canvas->setPixmap(QPixmap());
        ui.label_username->setText(QString::fromLocal8Bit("暂无可用存档"));
        return;
    }
    // 解析服务器返回的存档信息
    size_t pos = 0;
    std::string delimiter = ";";
    while ((pos = archives_info.find(delimiter)) != std::string::npos) {
        std::string archive = archives_info.substr(0, pos);
        // 解析用户名和文件名
        size_t slash_pos = archive.find("/");
        if (slash_pos != std::string::npos) {
            std::string author = archive.substr(0, slash_pos);
            std::string filename = archive.substr(slash_pos + 1);
            // 添加到存档列表
            m_available_archives.push_back(author + "/" + filename);
            m_archive_authors.push_back(author);
        }
        archives_info.erase(0, pos + delimiter.length());
    }
    // 如果没有可用存档，清空当前显示
    if (m_available_archives.empty()) {
        m_current_archive_index = 0;
        ui.label_Canvas->setPixmap(QPixmap());
        ui.label_username->setText(QString::fromLocal8Bit("暂无可用存档"));
    }
}

// 下载图像 更新画布预览图
void DownloadCanvas::updateCanvasPreview() {
    if (m_available_archives.empty()) {
        return;
    }
    // 确保索引在有效范围内
    m_current_archive_index = m_current_archive_index % m_available_archives.size();
    std::string archive_path = m_available_archives[m_current_archive_index];
    std::string author = m_archive_authors[m_current_archive_index];
    std::string archive_name = std::filesystem::path(archive_path).filename().string();
    if (!download_file("127.0.0.1", archive_name, author, "preview")) {
        return;
    }

    // 更新画布预览
    QPixmap pixmap(("preview/" + std::filesystem::path(archive_path).filename().string()).c_str());
    ui.label_Canvas->setPixmap(pixmap);
    ui.label_Canvas->setScaledContents(true);
    // 更新作者信息
    ui.label_username->setText(QString::fromLocal8Bit((std::string("作者：") + m_archive_authors[m_current_archive_index]).c_str()));

    // 更新AI作品描述
    if (!download_file("127.0.0.1", archive_name + ".txt", author, "preview")) {
        ui.textEdit->setText(QString::fromLocal8Bit(""));
        return;
    }
    std::string filepath = ("preview/" + std::filesystem::path(archive_path).filename().string() + ".txt").c_str();
    FILE* fp = nullptr;
    errno_t err;
    err = fopen_s(&fp, filepath.c_str(), "rb");
    if (err == 0) {
        char file_buffer[200000];
        fread(file_buffer, 1, sizeof(file_buffer) - 1, fp);
        ui.textEdit->setText(QString::fromLocal8Bit(file_buffer));
    }
    else {
        ui.textEdit->setText(QString::fromLocal8Bit(" "));
    }
    fclose(fp);
}

void DownloadCanvas::on_pushButton_2_clicked()
{
    if (m_available_archives.empty()) {
        QMessageBox::information(this, QString::fromLocal8Bit("提示"), QString::fromLocal8Bit("暂无可用存档"));
        return;
    }

    // 切换到下一个存档
    m_current_archive_index++;
    updateCanvasPreview();
}

void DownloadCanvas::on_pushButton_clicked()
{
    if (m_available_archives.empty()) {
        QMessageBox::information(this, QString::fromLocal8Bit("提示"), QString::fromLocal8Bit("暂无可用存档"));
        return;
    }
    // 获取当前存档的信息
    std::string archive_path = m_available_archives[m_current_archive_index];
    std::string author = m_archive_authors[m_current_archive_index];
    std::string archive_name = std::filesystem::path(archive_path).filename().string();
    // 开始下载存档
    // 下载bmp文件
    bool success = true;
    std::string save_path = m_username;
    if (!download_file("127.0.0.1", archive_name, author, save_path)) {
        success = false;
        return;
    }
    // 下载SeedRiseCanvas文件
    std::string canvas_name = std::filesystem::path(archive_name).stem().string() + ".SeedRiseCanvas";
    if (!download_file("127.0.0.1", canvas_name, author, save_path)) {
        success = false;
        return;
    }
    // 显示下载结果
    if (success) {
        QMessageBox::information(this, QString::fromLocal8Bit("下载成功"), QString::fromLocal8Bit("存档已成功下载到您的目录"));
    }
    else {
        QMessageBox::warning(this, QString::fromLocal8Bit("下载失败"), QString::fromLocal8Bit("存档下载失败，请检查网络连接或重试"));
    }
}
