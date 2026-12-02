#include "SeedRiseMain.h"
#include "SocketClient.h"
#include "User_Main.h"
#include <QMessageBox>

SeedRiseMain::SeedRiseMain(QWidget *parent)
    : QMainWindow(parent)
{
    ui.setupUi(this);
    setWindowFlags(windowFlags() & ~Qt::WindowMaximizeButtonHint);
    setFixedSize(this->width(), this->height());
}

SeedRiseMain::~SeedRiseMain()
{}

void SeedRiseMain::on_pushButton_clicked() {
    Set_Server_Ip("127.0.0.1");
    std::string username = ui.Text_username->text().toStdString();
    std::string password = ui.Text_password->text().toStdString();
    std::string Info = Socket_Send("Login|" + username + "|" + password);
    if (Info == "Ok!") {
        // 在堆上创建窗口，避免局部变量被销毁
        User_Main* window = new User_Main();
        window->InitWindow(username);
        window->show();
        this->hide();
        window->setAttribute(Qt::WA_DeleteOnClose);
    }
    else {
        QMessageBox msgBox2;
        msgBox2.setWindowTitle(QStringLiteral("登陆失败"));
        msgBox2.setText(QStringLiteral("登陆失败\n 请检查你的用户名和密码。"));
        msgBox2.setStandardButtons(QMessageBox::Ok);
        msgBox2.exec();
    }
}


void SeedRiseMain::on_pushButton_2_clicked() {
    Set_Server_Ip("127.0.0.1");
    std::string username = ui.Text_username->text().toStdString();
    std::string password = ui.Text_password->text().toStdString();
    std::string Info = Socket_Send("New|" + username + "|" + password);
    if (Info == "OK!") {
        QMessageBox msgBox2;
        msgBox2.setWindowTitle(QStringLiteral("完成"));
        msgBox2.setText(QStringLiteral("已注册\n 用户名: ") + ui.Text_username->text() + QStringLiteral("\n 密码：") + ui.Text_password->text());
        msgBox2.setStandardButtons(QMessageBox::Ok);
        msgBox2.exec();
    }
    else {
        QMessageBox msgBox2;
        msgBox2.setWindowTitle(QStringLiteral("注册失败"));
        msgBox2.setText(QStringLiteral("注册失败\n 请检查你的网络连接。"));
        msgBox2.setStandardButtons(QMessageBox::Ok);
        msgBox2.exec();
    }
}