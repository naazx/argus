#include <QApplication>
#include <QTranslator>

#include "Language.h"
#include "MainWindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Argus");
    QApplication::setOrganizationName("Argus");

    QTranslator translator;
    if (language::load(translator))
        QApplication::installTranslator(&translator);

    QApplication::setStyle("Fusion");

    MainWindow window;
    window.show();

    return app.exec();
}
