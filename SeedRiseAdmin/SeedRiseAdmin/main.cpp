#include "SeedRiseAdmin.h"
#include <QtWidgets/QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    SeedRiseAdmin window;
    window.show();
    return app.exec();
}
