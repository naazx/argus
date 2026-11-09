#include "PerformancePage.h"

#include <algorithm>

#include <QApplication>
#include <QChart>
#include <QChartView>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineSeries>
#include <QMessageBox>
#include <QPen>
#include <QPushButton>
#include <QValueAxis>
#include <QVBoxLayout>

#include "ChartStyle.h"
#include "DisplayText.h"

namespace {

// Ті самі параметри, що й у стандартного правила частоти; 4 рахунки — щоб історія кожного
// була довгою і різниця між O(1) і O(k) була помітна.
const argus::FrequencyLimits kLimits{3, 60};
constexpr std::size_t kAccounts = 4;
const std::vector<std::size_t> kSizes{2'000, 4'000, 8'000, 16'000, 32'000};

// RAII для курсора «зачекайте»: поставити в конструкторі, прибрати в деструкторі.
// Курсор повернеться навіть тоді, коли замір кине виняток.
class WaitCursor {
public:
    WaitCursor() { QApplication::setOverrideCursor(Qt::WaitCursor); }
    ~WaitCursor() { QApplication::restoreOverrideCursor(); }
    WaitCursor(const WaitCursor&) = delete;
    WaitCursor& operator=(const WaitCursor&) = delete;
};

} // namespace

PerformancePage::PerformancePage(QWidget* parent)
    : QWidget(parent)
{
    auto* intro = new QLabel("Правило частоти написане двома способами з однаковим результатом. Ковзне вікно "
                             "пам'ятає часи останніх операцій і працює за O(1) на транзакцію; наївний спосіб "
                             "щоразу переглядає всю історію рахунку — O(k). Замір покаже різницю на практиці.",
        this);
    intro->setWordWrap(true);
    intro->setProperty("role", "muted");

    runButton_ = new QPushButton("Виміряти", this);
    runButton_->setProperty("variant", "primary"); // головна кнопка сторінки — заливка кольором теми
    runButton_->setCursor(Qt::PointingHandCursor);
    // Сигнал clicked кнопки → наш метод runBenchmark.
    connect(runButton_, &QPushButton::clicked, this, &PerformancePage::runBenchmark);

    result_ = new QLabel(this);
    result_->setWordWrap(true);

    chartCard_ = new QFrame(this);
    chartCard_->setObjectName("card");
    chartView_ = new QChartView(chartCard_);
    chartView_->setRenderHint(QPainter::Antialiasing);
    auto* cardLayout = new QVBoxLayout(chartCard_);
    cardLayout->setContentsMargins(8, 8, 8, 8);
    cardLayout->addWidget(chartView_);
    chartCard_->setVisible(false);

    auto* top = new QHBoxLayout();
    top->setSpacing(12);
    top->addWidget(runButton_);
    top->addWidget(result_, 1);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);
    layout->addWidget(intro);
    layout->addLayout(top);
    layout->addWidget(chartCard_, 1);
    layout->addStretch(); // поки графіка немає, тексти тримаються вгорі
}

void PerformancePage::applyTheme(const Theme& theme)
{
    theme_ = theme;
    runButton_->setIcon(theme.icon("zap", theme.colors().onPrimary));
    if (!points_.empty())
        showResults(points_);
}

void PerformancePage::runBenchmark()
{
    try {
        // Замір займає близько секунди, і весь цей час вікно не реагує: цикл подій зайнятий
        // нашим кодом. Тому показуємо курсор очікування. (Винести замір в окремий потік — ідея
        // на майбутнє.)
        const WaitCursor wait;
        const argus::FrequencyBenchmark benchmark(kLimits, kAccounts, 1);
        points_ = benchmark.measure(kSizes);
        showResults(points_);
    } catch (const std::exception& error) {
        QMessageBox::critical(this, "Замір не вдався", fromStd(error.what()));
    }
}

void PerformancePage::showResults(const std::vector<argus::BenchmarkPoint>& points)
{
    const ThemeColors& c = theme_.colors();

    // QLineSeries — лінія з точок (x, y): x — кількість транзакцій, y — час у мс.
    // Лінії відрізняються не лише кольором, а й видом: суцільна проти пунктирної, і на обох — точки.
    auto* sliding = new QLineSeries();
    sliding->setName("Ковзне вікно, O(1)");
    sliding->setPen(QPen(c.primary, 3));
    auto* naive = new QLineSeries();
    naive->setName("Наївний перегляд, O(k)");
    naive->setPen(QPen(c.accent, 3, Qt::DashLine));

    bool allSame = true;
    double maxTime = 0.0;
    for (const argus::BenchmarkPoint& point : points) {
        sliding->append(static_cast<double>(point.transactions), point.slidingWindowMs);
        naive->append(static_cast<double>(point.transactions), point.naiveMs);
        allSame = allSame && point.sameResult;
        maxTime = std::max({maxTime, point.slidingWindowMs, point.naiveMs});
    }
    for (QLineSeries* series : {sliding, naive}) {
        series->setPointsVisible(true);
        series->setMarkerSize(8);
    }

    auto* chart = new QChart();
    chart->addSeries(sliding);
    chart->addSeries(naive);
    chart->setTitle("Час аналізу залежно від кількості транзакцій");

    auto* axisX = new QValueAxis();
    axisX->setTitleText("транзакцій");
    axisX->setLabelFormat("%d");
    axisX->setRange(0, static_cast<double>(points.back().transactions));
    axisX->setTickCount(5);
    auto* axisY = new QValueAxis();
    axisY->setTitleText("мс");
    axisY->setLabelFormat("%d");
    axisY->setRange(0, maxTime * 1.1);
    axisY->applyNiceNumbers(); // поділки «гарними» числами: 0, 200, 400…, а не 0, 198, 396…
    chart->addAxis(axisX, Qt::AlignBottom);
    chart->addAxis(axisY, Qt::AlignLeft);
    for (QLineSeries* series : {sliding, naive}) {
        series->attachAxis(axisX);
        series->attachAxis(axisY);
    }
    applyChartStyle(chart, theme_);

    QChart* old = chartView_->chart();
    chartView_->setChart(chart);
    delete old;
    chartCard_->setVisible(true);

    const argus::BenchmarkPoint& last = points.back();
    const double ratio = last.slidingWindowMs > 0.0 ? last.naiveMs / last.slidingWindowMs : 0.0;
    result_->setText(QString("На <b>%1</b> транзакцій: ковзне вікно — <b>%2 мс</b>, наївний спосіб — <b>%3 мс</b>, "
                             "у <b>%4</b> раза повільніше. %5")
                         .arg(last.transactions)
                         .arg(last.slidingWindowMs, 0, 'f', 1)
                         .arg(last.naiveMs, 0, 'f', 1)
                         .arg(ratio, 0, 'f', 1)
                         .arg(allSame ? "Результати обох способів однакові." : "Увага: результати відрізняються!"));
}
