#pragma once
#include <QMainWindow>
#include <vector>
#include <string>
#include "ui_DownloadCanvas.h"

class DownloadCanvas : public QMainWindow
{
    Q_OBJECT

public:
    DownloadCanvas(QWidget* parent = nullptr);
    ~DownloadCanvas();
    void InitWindow(std::string username);

private slots:
    void on_pushButton_2_clicked(); // 下一个存档按钮
    void on_pushButton_clicked(); // 下载此存档按钮

private:
    Ui::Form ui;
    std::string m_username;
    std::vector<std::string> m_available_archives; // 存储可用存档的路径
    std::vector<std::string> m_archive_authors; // 存储每个存档的作者
    int m_current_archive_index; // 当前显示的存档索引

    void loadAvailableArchives(); // 加载可用的存档列表
    void updateCanvasPreview(); // 更新画布预览
    std::string getArchivesFromServer(); // 从服务器获取存档列表
};
