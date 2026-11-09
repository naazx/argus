#include "ChartStyle.h"

#include <QChart>
#include <QPalette>
#include <QWidget>

void applyChartStyle(QChart* chart, const QWidget* host)
{
    // Тема системи визначається за кольором фону вікна: темний фон — темна тема.
    const bool dark = host->palette().color(QPalette::Window).lightness() < 128;
    chart->setTheme(dark ? QChart::ChartThemeDark : QChart::ChartThemeLight);
    chart->setBackgroundVisible(false);
    chart->setAnimationOptions(QChart::SeriesAnimations); // стовпчики й лінії «виростають» при появі
}
