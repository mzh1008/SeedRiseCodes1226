#include "SeedRiseMain.h"
#include <QtWidgets/QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    SeedRiseMain window;
    window.show();
    return app.exec();
}
