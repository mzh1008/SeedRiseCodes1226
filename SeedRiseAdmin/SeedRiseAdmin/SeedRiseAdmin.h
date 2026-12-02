#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_SeedRiseAdmin.h"

class SeedRiseAdmin : public QMainWindow
{
    Q_OBJECT

public:
    SeedRiseAdmin(QWidget *parent = nullptr);
    ~SeedRiseAdmin();

private:
    Ui::SeedRiseAdminClass ui;
    void InitWindow();

private slots:
    void on_pushButton_clicked();
    void on_pushButton_2_clicked();
};

