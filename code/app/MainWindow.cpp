#include "MainWindow.h"

#include <QLabel>

#include "argus/version.h"

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    const auto title = QString("Argus %1").arg(QString::fromStdString(argus::version()));
    setWindowTitle(title);
    resize(900, 600);

    auto* label = new QLabel(title + "\nАналіз транзакцій і виявлення шахрайства", this);
    label->setAlignment(Qt::AlignCenter);
    setCentralWidget(label);
}
