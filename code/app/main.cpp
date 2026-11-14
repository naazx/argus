#include <QApplication>

#include "MainWindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Argus");
    QApplication::setOrganizationName("Argus");

    QApplication::setStyle("Fusion");

    MainWindow window;
    window.show();

    return app.exec();
}
