#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_User_Main.h"

class User_Main : public QMainWindow
{
    Q_OBJECT

public:
    User_Main(QWidget* parent = nullptr);
    ~User_Main();
    void InitWindow(std::string);
    void sync_canvas();

private:
    Ui::User_Main ui;

private slots:
    void on_pushButton_clicked();
    void on_pushButton_2_clicked();
    void on_pushButton_3_clicked();
    void on_pushButton_4_clicked();
    void on_pushButton_5_clicked();
    void on_pushButton_6_clicked(); // 查看创意工坊
    void on_pushButton_7_clicked(); // 作为主机启动
    void on_pushButton_8_clicked(); // 作为客户端启动
    void onChildWindowClosed();
};

