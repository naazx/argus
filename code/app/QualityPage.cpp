#include "QualityPage.h"

#include <QBarCategoryAxis>
#include <QBarSeries>
#include <QBarSet>
#include <QChart>
#include <QChartView>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QStringList>
#include <QTableWidget>
#include <QValueAxis>
#include <QVBoxLayout>

#include "ChartStyle.h"
#include "DisplayText.h"

namespace {

QString percent(double value)
{
    return QString::number(value * 100.0, 'f', 0) + " %";
}

// QTableWidget, на відміну від QTableView з моделлю, сам зберігає свої клітинки: кожна —
// об'єкт QTableWidgetItem. Для маленьких таблиць, які лише показують кілька чисел, це простіше,
// ніж писати модель. Таблиця стає власником item і видалить його сама.
void setCell(QTableWidget* table, int row, int column, const QString& text, bool alignRight = false)
{
    auto* item = new QTableWidgetItem(text);
    if (alignRight)
        item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    table->setItem(row, column, item);
}

// Висота рівно під усі рядки, щоб таблицю не треба було прокручувати.
void fitHeightToRows(QTableWidget* table)
{
    const int rows = table->rowCount() * table->verticalHeader()->defaultSectionSize();
    table->setMinimumHeight(table->horizontalHeader()->height() + rows + 2 * table->frameWidth());
}

QTableWidget* makeTable(const QStringList& headers, QWidget* parent)
{
    auto* table = new QTableWidget(0, static_cast<int>(headers.size()), parent);
    table->setHorizontalHeaderLabels(headers);
    table->verticalHeader()->hide();
    table->setEditTriggers(QAbstractItemView::NoEditTriggers); // лише для читання
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->horizontalHeader()->setStretchLastSection(true);
    return table;
}

} // namespace

QualityPage::QualityPage(QWidget* parent)
    : QWidget(parent)
{
    hint_ = new QLabel(this);
    hint_->setWordWrap(true);

    rules_ = makeTable({"Правило", "Влучило (TP)", "Хибні тривоги (FP)", "Пропущено (FN)", "Точність", "Повнота", "F1"}, this);
    scenarios_ = makeTable({"Сценарій", "Знайдено"}, this);

    // QChartView — віджет, що показує графік (QChart). Згладжування робить лінії рівними.
    chartView_ = new QChartView(this);
    chartView_->setRenderHint(QPainter::Antialiasing);
    chartView_->setMinimumHeight(260);

    auto* tables = new QHBoxLayout();
    tables->addWidget(rules_, 3);
    tables->addWidget(scenarios_, 1);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(hint_);
    layout->addLayout(tables);
    layout->addWidget(chartView_, 1);

    showNoLabels();
}

void QualityPage::showNoLabels()
{
    hint_->setText("Щоб оцінити правила, потрібні правильні відповіді: згенеруйте дані (⌘N) або відкрийте "
                   "папку з labels.csv.");
    rules_->setRowCount(0);
    scenarios_->setRowCount(0);
    rules_->setEnabled(false);
    scenarios_->setEnabled(false);
    chartView_->setVisible(false);
}

void QualityPage::showQuality(
    const std::vector<argus::RuleQuality>& quality, const std::vector<argus::ScenarioCoverage>& coverage)
{
    hint_->setText("Точність — яка частка спрацювань правила справді шахрайство. Повнота — яку частку всього "
                   "шахрайства правило знайшло. F1 поєднує обидві в одне число.");
    rules_->setEnabled(true);
    scenarios_->setEnabled(true);
    fillRulesTable(quality);
    fillScenariosTable(coverage);
    showChart(quality);
}

void QualityPage::fillRulesTable(const std::vector<argus::RuleQuality>& quality)
{
    rules_->setRowCount(static_cast<int>(quality.size()));
    for (int row = 0; row < static_cast<int>(quality.size()); ++row) {
        const argus::RuleQuality& q = quality[static_cast<std::size_t>(row)];
        setCell(rules_, row, 0, fromStd(q.ruleName));
        setCell(rules_, row, 1, QString::number(q.truePositives), true);
        setCell(rules_, row, 2, QString::number(q.falsePositives), true);
        setCell(rules_, row, 3, QString::number(q.falseNegatives), true);
        setCell(rules_, row, 4, percent(q.precision()), true);
        setCell(rules_, row, 5, percent(q.recall()), true);
        setCell(rules_, row, 6, QString::number(q.f1(), 'f', 2), true);
    }
    rules_->resizeColumnsToContents();
    fitHeightToRows(rules_);
}

void QualityPage::fillScenariosTable(const std::vector<argus::ScenarioCoverage>& coverage)
{
    scenarios_->setRowCount(static_cast<int>(coverage.size()));
    for (int row = 0; row < static_cast<int>(coverage.size()); ++row) {
        const argus::ScenarioCoverage& c = coverage[static_cast<std::size_t>(row)];
        setCell(scenarios_, row, 0, scenarioTitle(c.scenario));
        setCell(scenarios_, row, 1, QString("%1 з %2").arg(c.caught).arg(c.total), true);
    }
    scenarios_->resizeColumnsToContents();
    fitHeightToRows(scenarios_);
}

void QualityPage::showChart(const std::vector<argus::RuleQuality>& quality)
{
    // Стовпчикова діаграма з групами: для кожного правила два стовпчики — точність і повнота.
    // QBarSet — один «колір» стовпчиків (усі значення точності), QBarSeries — усі набори разом.
    auto* precision = new QBarSet("Точність");
    auto* recall = new QBarSet("Повнота");
    QStringList categories;
    for (const argus::RuleQuality& q : quality) {
        *precision << q.precision() * 100.0;
        *recall << q.recall() * 100.0;
        categories << fromStd(q.ruleName);
    }
    auto* series = new QBarSeries();
    series->append(precision); // series стає власником наборів
    series->append(recall);

    auto* chart = new QChart();
    chart->addSeries(series); // а chart — власником series
    chart->setTitle("Якість правил, %");

    // Осі: знизу — назви правил, зліва — відсотки від 0 до 100.
    auto* axisX = new QBarCategoryAxis();
    axisX->append(categories);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);
    auto* axisY = new QValueAxis();
    axisY->setRange(0, 100);
    axisY->setLabelFormat("%d");
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    applyChartStyle(chart, this);

    // setChart передає новий графік у власність view, але старий не видаляє — це робимо самі.
    QChart* old = chartView_->chart();
    chartView_->setChart(chart);
    delete old;
    chartView_->setVisible(true);
}
