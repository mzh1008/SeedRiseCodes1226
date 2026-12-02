#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_SeedRiseMain.h"

class SeedRiseMain : public QMainWindow
{
    Q_OBJECT

public:
    SeedRiseMain(QWidget *parent = nullptr);
    ~SeedRiseMain();

private:
    Ui::SeedRiseMainClass ui;

private slots:
    void on_pushButton_clicked();
    void on_pushButton_2_clicked();
};

