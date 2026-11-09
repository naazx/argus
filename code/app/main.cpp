#include <QApplication>

#include "MainWindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Argus");
    QApplication::setOrganizationName("Argus"); // потрібно QSettings, щоб знати, куди зберігати налаштування

    // Fusion — вбудований у Qt стиль, однаковий на всіх системах. Нативний стиль macOS частину
    // правил таблиці стилів ігнорує, а з Fusion власне оформлення виглядає однаково всюди.
    QApplication::setStyle("Fusion");

    MainWindow window;
    window.show();

    return app.exec();
}
