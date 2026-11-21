#include "PerformancePage.h"

#include <algorithm>

#include <QChart>
#include <QChartView>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineSeries>
#include <QMessageBox>
#include <QPen>
#include <QProgressBar>
#include <QPushButton>
#include <QtConcurrent/QtConcurrentRun>
#include <QValueAxis>
#include <QVBoxLayout>

#include "ChartStyle.h"
#include "DisplayText.h"

namespace {

const argus::FrequencyLimits kLimits{3, 60};
constexpr std::size_t kAccounts = 4;
const std::vector<std::size_t> kSizes{2'000, 4'000, 8'000, 16'000, 32'000, 64'000, 128'000};

} // namespace

PerformancePage::PerformancePage(QWidget* parent)
    : QWidget(parent)
{
    auto* intro = new QLabel(tr("The frequency rule is written in two ways with the same result. The sliding window remembers the times of recent transactions and takes O(1) per transaction; the naive way scans the whole account history every time, O(k). The benchmark shows the difference in practice."),
        this);
    intro->setWordWrap(true);
    intro->setProperty("role", "muted");

    runButton_ = new QPushButton(tr("Run Benchmark"), this);
    runButton_->setProperty("variant", "primary");
    runButton_->setCursor(Qt::PointingHandCursor);
    connect(runButton_, &QPushButton::clicked, this, &PerformancePage::startOrCancel);
    connect(&watcher_, &QFutureWatcherBase::finished, this, &PerformancePage::finish);

    progress_ = new QProgressBar(this);
    progress_->setRange(0, static_cast<int>(kSizes.size()));
    progress_->setTextVisible(false);
    progress_->setMaximumWidth(180);
    progress_->setVisible(false);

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
    top->addWidget(progress_);
    top->addWidget(result_, 1);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);
    layout->addWidget(intro);
    layout->addLayout(top);
    layout->addWidget(chartCard_, 1);
    layout->addStretch();
}

void PerformancePage::applyTheme(const Theme& theme)
{
    theme_ = theme;
    runButton_->setIcon(theme.icon("zap", theme.colors().onPrimary));
    if (!points_.empty())
        showResults(points_);
}

PerformancePage::~PerformancePage()
{
    cancel_->store(true);
    watcher_.waitForFinished(); // the worker posts results to this page, so it must not outlive it
}

void PerformancePage::startOrCancel()
{
    if (watcher_.isRunning()) {
        cancel_->store(true);
        runButton_->setEnabled(false); // stops after the size being measured
        return;
    }

    points_.clear();
    cancel_->store(false);
    progress_->setValue(0);
    progress_->setVisible(true);
    runButton_->setText(tr("Cancel"));

    watcher_.setFuture(QtConcurrent::run([this, cancel = cancel_] {
        const argus::FrequencyBenchmark benchmark(kLimits, kAccounts, 1);
        return benchmark.measure(kSizes, [this, cancel](const argus::BenchmarkPoint& point) {
            QMetaObject::invokeMethod(this, [this, point] { addPoint(point); }, Qt::QueuedConnection);
            return !cancel->load();
        });
    }));
}

void PerformancePage::addPoint(const argus::BenchmarkPoint& point)
{
    points_.push_back(point);
    progress_->setValue(static_cast<int>(points_.size()));
    showResults(points_);
}

void PerformancePage::finish()
{
    progress_->setVisible(false);
    runButton_->setEnabled(true);
    runButton_->setText(tr("Run Benchmark"));
    try {
        watcher_.waitForFinished();
        watcher_.result();
    } catch (const std::exception& error) {
        QMessageBox::critical(this, tr("Benchmark failed"), fromStd(error.what()));
    }
}

void PerformancePage::showResults(const std::vector<argus::BenchmarkPoint>& points)
{
    const ThemeColors& c = theme_.colors();

    auto* sliding = new QLineSeries();
    sliding->setName(tr("Sliding window, O(1)"));
    sliding->setPen(QPen(c.primary, 3));
    auto* naive = new QLineSeries();
    naive->setName(tr("Naive scan, O(k)"));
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
    chart->setTitle(tr("Analysis time by number of transactions"));

    auto* axisX = new QValueAxis();
    axisX->setTitleText(tr("transactions"));
    axisX->setLabelFormat("%d");
    axisX->setRange(0, static_cast<double>(points.back().transactions));
    axisX->setTickCount(5);
    auto* axisY = new QValueAxis();
    axisY->setTitleText(tr("ms"));
    axisY->setLabelFormat("%d");
    axisY->setRange(0, maxTime * 1.1);
    axisY->applyNiceNumbers();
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
    result_->setText(tr("On <b>%1</b> transactions: sliding window <b>%2 ms</b>, naive way <b>%3 ms</b>, <b>%4</b> times slower. %5")
                         .arg(last.transactions)
                         .arg(last.slidingWindowMs, 0, 'f', 1)
                         .arg(last.naiveMs, 0, 'f', 1)
                         .arg(ratio, 0, 'f', 1)
                         .arg(allSame ? tr("Both ways give the same results.") : tr("Warning: the results differ!")));
}
