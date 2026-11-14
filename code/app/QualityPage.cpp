#include "QualityPage.h"

#include <QBarCategoryAxis>
#include <QHorizontalBarSeries>
#include <QBarSet>
#include <QChart>
#include <QChartView>
#include <QFrame>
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

void setCell(QTableWidget* table, int row, int column, const QString& text, bool alignRight = false)
{
    auto* item = new QTableWidgetItem(text);
    if (alignRight)
        item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    table->setItem(row, column, item);
}

void fitHeightToRows(QTableWidget* table)
{
    const int rows = table->rowCount() * table->verticalHeader()->defaultSectionSize();
    table->setMinimumHeight(table->horizontalHeader()->sizeHint().height() + rows + 2 * table->frameWidth() + 2);
}

QTableWidget* makeTable(const QStringList& headers, QWidget* parent)
{
    auto* table = new QTableWidget(0, static_cast<int>(headers.size()), parent);
    table->setHorizontalHeaderLabels(headers);
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(32);
    table->setShowGrid(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::NoSelection);
    table->setFocusPolicy(Qt::NoFocus);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    return table;
}

} // namespace

QualityPage::QualityPage(QWidget* parent)
    : QWidget(parent)
{
    hint_ = new QLabel(this);
    hint_->setWordWrap(true);
    hint_->setProperty("role", "muted");

    rules_ = makeTable({"Правило", "TP", "FP", "FN", "Точність", "Повнота", "F1"}, this);
    const QStringList tips{"", "Влучило: спрацювало на шахрайстві", "Хибні тривоги: спрацювало на чесній операції",
        "Пропущено: шахрайство, якого правило не помітило", "", "", "Поєднання точності й повноти"};
    for (int column = 0; column < tips.size(); ++column)
        rules_->horizontalHeaderItem(column)->setToolTip(tips[column]);
    scenarios_ = makeTable({"Сценарій", "Знайдено"}, this);

    chartCard_ = new QFrame(this);
    chartCard_->setObjectName("card");
    chartView_ = new QChartView(chartCard_);
    chartView_->setRenderHint(QPainter::Antialiasing);
    chartView_->setMinimumHeight(320);
    auto* cardLayout = new QVBoxLayout(chartCard_);
    cardLayout->setContentsMargins(8, 8, 8, 8);
    cardLayout->addWidget(chartView_);

    auto* tables = new QVBoxLayout();
    tables->setSpacing(12);
    tables->addWidget(rules_);
    tables->addWidget(scenarios_);
    tables->addStretch();

    auto* body = new QHBoxLayout();
    body->setSpacing(12);
    body->addLayout(tables, 5);
    body->addWidget(chartCard_, 6);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);
    layout->addWidget(hint_);
    layout->addLayout(body, 1);

    showNoLabels();
}

void QualityPage::showNoLabels()
{
    hint_->setText("Щоб оцінити правила, потрібні правильні відповіді: згенеруйте дані (⌘N) або відкрийте "
                   "папку з labels.csv.");
    quality_.clear();
    rules_->setRowCount(0);
    scenarios_->setRowCount(0);
    rules_->setEnabled(false);
    scenarios_->setEnabled(false);
    chartCard_->setVisible(false);
}

void QualityPage::showQuality(
    const std::vector<argus::RuleQuality>& quality, const std::vector<argus::ScenarioCoverage>& coverage)
{
    hint_->setText("Точність — яка частка спрацювань правила справді шахрайство. Повнота — яку частку всього "
                   "шахрайства правило знайшло. F1 поєднує обидві в одне число.");
    quality_ = quality;
    rules_->setEnabled(true);
    scenarios_->setEnabled(true);
    fillRulesTable(quality);
    fillScenariosTable(coverage);
    showChart(quality);
}

void QualityPage::applyTheme(const Theme& theme)
{
    theme_ = theme;
    if (!quality_.empty())
        showChart(quality_);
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
    if (!quality.empty()) {
        for (int column = 0; column < rules_->columnCount(); ++column) {
            QFont font = rules_->item(rules_->rowCount() - 1, column)->font();
            font.setWeight(QFont::DemiBold);
            rules_->item(rules_->rowCount() - 1, column)->setFont(font);
        }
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
    auto* precision = new QBarSet("Точність");
    auto* recall = new QBarSet("Повнота");
    QStringList categories;
    for (auto it = quality.rbegin(); it != quality.rend(); ++it) {
        *precision << qRound(it->precision() * 100.0);
        *recall << qRound(it->recall() * 100.0);
        categories << fromStd(it->ruleName);
    }
    const ThemeColors& c = theme_.colors();
    for (QBarSet* set : {precision, recall}) {
        set->setBorderColor(Qt::transparent);
        set->setLabelColor(c.text);
    }
    precision->setColor(c.primary);
    recall->setColor(c.accent);

    auto* series = new QHorizontalBarSeries();
    series->append(precision);
    series->append(recall);
    series->setBarWidth(0.7);
    series->setLabelsVisible(true);
    series->setLabelsPosition(QAbstractBarSeries::LabelsOutsideEnd);
    series->setLabelsFormat("@value");

    auto* chart = new QChart();
    chart->addSeries(series);
    chart->setTitle("Точність і повнота, %");

    auto* rulesAxis = new QBarCategoryAxis();
    rulesAxis->append(categories);
    chart->addAxis(rulesAxis, Qt::AlignLeft);
    series->attachAxis(rulesAxis);
    auto* percentAxis = new QValueAxis();
    percentAxis->setRange(0, 110);
    percentAxis->setTickCount(12);
    percentAxis->setLabelFormat("%d");
    chart->addAxis(percentAxis, Qt::AlignBottom);
    series->attachAxis(percentAxis);

    applyChartStyle(chart, theme_);
    rulesAxis->setGridLineVisible(false);

    QChart* old = chartView_->chart();
    chartView_->setChart(chart);
    delete old;
    chartCard_->setVisible(true);
}
