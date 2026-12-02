#include "User_Main.h"
#include "DownloadCanvas.h"
#include <Windows.h>
#include <iostream>
#include <QDateTime>
#include <vector>
#include <filesystem>
#include <thread>
#include <QTimer>
#include <QtConcurrent/QtConcurrent>
#include <file_send.h>
#include <QInputDialog>
#include <QMessageBox>

User_Main::User_Main(QWidget* parent)
    : QMainWindow(parent)
{
    ui.setupUi(this);
    //setWindowFlags(Qt::FramelessWindowHint);
    setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint);
    setFixedSize(this->width(), this->height());
}

User_Main::~User_Main()
{

}

std::string username;
std::vector<std::string> p;
int current_id = 0;
bool update_flag;

void User_Main::sync_canvas() {
    // 更新UI状态
    ui.pushButton_5->setDisabled(true);
    ui.pushButton_5->setText(QString::fromLocal8Bit("正在上传..."));

    // 异步执行同步操作
    QFuture<void> future = QtConcurrent::run([this]() {
        // 执行实际的同步操作
        std::string path = username;
        update_flag = true;
        if (!p.empty()) {
            if (!send_file("127.0.0.1", p[current_id], username)) {
                update_flag = false;
            }
            else if (!send_file("127.0.0.1", std::filesystem::path(p[current_id].c_str()).replace_extension(".SeedRiseCanvas").string(), username)) {
                update_flag = false;
            }
        }
        /*for (const auto& file1 : std::filesystem::directory_iterator(username)) {
            if (!send_file("127.0.0.1", file1.path().string(), username)) {
                break;
            }
        }*/
        // 返回到主线程更新UI
        QMetaObject::invokeMethod(this, [this]() {
            if (update_flag) {
                ui.pushButton_5->setText(QString::fromLocal8Bit("上传已完成."));

                // 3秒后恢复按钮
                QTimer::singleShot(3000, this, [this]() {
                    ui.pushButton_5->setDisabled(false);
                    ui.pushButton_5->setText(QString::fromLocal8Bit("上传至创意工坊"));
                    });
            }
            else {
                ui.pushButton_5->setText(QString::fromLocal8Bit("上传失败."));

                // 3秒后恢复按钮
                QTimer::singleShot(3000, this, [this]() {
                    ui.pushButton_5->setDisabled(false);
                    ui.pushButton_5->setText(QString::fromLocal8Bit("上传至创意工坊"));
                    });
            }
            });
        });
}

void User_Main::InitWindow(std::string str) {

    username = str;
    ui.label_username->setText(QString::fromLocal8Bit(("用户名：" + str).c_str()));

    p.clear();
    std::string path = username;
    if (!std::filesystem::exists(path)) {
        std::filesystem::create_directory(path);
    }
    for (const auto& file : std::filesystem::directory_iterator(path)) {
        if (file.path().extension().string() == ".bmp") {
            p.push_back(file.path().string());
        }
    }

    if (!p.empty()) {
        QPixmap pixmap((p[current_id]).c_str());
        ui.label_Canvas->setPixmap(pixmap);
    }
    else {
        current_id = 0;
        ui.label_Canvas->setPixmap(QPixmap());
    }
    ui.label_Canvas->setScaledContents(true);

    //sync_canvas();
}

void User_Main::on_pushButton_clicked() {
    this->hide();
    QDateTime current = QDateTime::currentDateTime();
    std::string current_time = current.toString("yyyy-MM-dd-HH-mm-ss").toStdString();
    system((std::string("SeedRise.exe ") + "New " + username + "/" + current_time).c_str());
    InitWindow(username);
    this->show();
}

void User_Main::on_pushButton_2_clicked() {
    if (p.empty()) return;
    this->hide();
    system((std::string("SeedRise.exe ") + "Load " + username + "/" + std::filesystem::path(p[current_id]).stem().string()).c_str());
    InitWindow(username);
    this->show();
}

void User_Main::on_pushButton_3_clicked() {
    if (p.empty()) return;
    std::filesystem::path file_path = p[current_id];
    if (std::filesystem::exists(file_path)) {
        std::filesystem::remove(file_path);

        std::filesystem::path canvas_path = file_path;
        canvas_path.replace_extension("SeedRiseCanvas");
        std::filesystem::remove(canvas_path);
    }
    current_id = 0;
    InitWindow(username);
}

void User_Main::on_pushButton_4_clicked() {
    current_id++;
    if (current_id >= p.size()) {
        current_id = 0;
    }
    InitWindow(username);
}

void User_Main::on_pushButton_5_clicked() {
    sync_canvas();
}

void User_Main::on_pushButton_6_clicked() {
    // 创建创意工坊界面并显示
    DownloadCanvas* canvasWindow = new DownloadCanvas();
    canvasWindow->InitWindow(username);
    canvasWindow->show();
    // 设置窗口关闭时自动删除
    canvasWindow->setAttribute(Qt::WA_DeleteOnClose);
    connect(canvasWindow, &QObject::destroyed,
        this, &User_Main::onChildWindowClosed);
}

void User_Main::onChildWindowClosed() {
    InitWindow(username);
}

std::string getIPAddress() {
    WSADATA wsaData;
    char hostName[256];

    if (WSAStartup(MAKEWORD(2, 0), &wsaData) == 0) {
        if (gethostname(hostName, sizeof(hostName)) == 0) {
            hostent* host = gethostbyname(hostName);
            if (host != nullptr) {
                return inet_ntoa(*(struct in_addr*)*host->h_addr_list);
            }
        }
    }
    return "127.0.0.1";
}

void User_Main::on_pushButton_7_clicked() {
    this->hide();
    QDateTime current = QDateTime::currentDateTime();
    std::string current_time = current.toString("yyyy-MM-dd-HH-mm-ss").toStdString();

    // 获取IP并且弹窗显示

    QMessageBox msgBox2;
    msgBox2.setWindowTitle(QStringLiteral("即将启动游戏"));
    msgBox2.setText(QStringLiteral("即将启动游戏\n 你的IP地址: \n") + QString::fromLocal8Bit(getIPAddress().c_str()));
    msgBox2.setStandardButtons(QMessageBox::Ok);
    msgBox2.exec();

    system((std::string("SeedRise.exe ") + "Server " + username + "/" + current_time).c_str());
    this->show();
}

void User_Main::on_pushButton_8_clicked() {
    this->hide();
    bool is_ok = false;
    QString input_ip = QInputDialog::getText(this, QString::fromLocal8Bit("请输入对方IP地址"), QString::fromLocal8Bit("请输入对方IP地址"), QLineEdit::Normal, "", &is_ok);
    if (is_ok) {
        system((std::string("SeedRise.exe ") + "Client " + input_ip.toStdString()).c_str());
    }
    this->show();
}