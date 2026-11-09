#include "ChartStyle.h"

#include <QAbstractAxis>
#include <QChart>
#include <QFont>
#include <QLegend>
#include <QPen>

#include "Theme.h"

void applyChartStyle(QChart* chart, const Theme& theme)
{
    const ThemeColors& c = theme.colors();

    chart->setBackgroundVisible(false); // фон дає картка, на якій лежить графік
    chart->setPlotAreaBackgroundVisible(false);
    chart->setMargins(QMargins(4, 4, 4, 4));
    chart->setAnimationOptions(QChart::SeriesAnimations); // стовпчики й лінії «виростають» при появі

    QFont title = chart->titleFont();
    title.setPointSize(13);
    title.setWeight(QFont::DemiBold);
    chart->setTitleFont(title);
    chart->setTitleBrush(c.text);

    chart->legend()->setLabelColor(c.text);
    chart->legend()->setAlignment(Qt::AlignTop);

    for (QAbstractAxis* axis : chart->axes()) {
        axis->setLabelsColor(c.textMuted);
        axis->setTitleBrush(c.textMuted);
        axis->setLinePen(QPen(c.border, 1));
        axis->setGridLineColor(c.border);
        axis->setMinorGridLineVisible(false);
    }
}
