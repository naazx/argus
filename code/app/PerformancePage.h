#pragma once

#include <atomic>
#include <memory>
#include <vector>

#include <QFutureWatcher>

#include <QWidget>

#include "Theme.h"
#include "Themeable.h"
#include "argus/frequency_benchmark.h"

class QChartView;
class QFrame;
class QLabel;
class QProgressBar;
class QPushButton;

class PerformancePage final : public QWidget, public Themeable {
    Q_OBJECT

public:
    explicit PerformancePage(QWidget* parent = nullptr);
    ~PerformancePage() override;

    void applyTheme(const Theme& theme) override;

private:
    void startOrCancel();
    void addPoint(const argus::BenchmarkPoint& point);
    void finish();
    void showResults(const std::vector<argus::BenchmarkPoint>& points);

    Theme theme_ = Theme::light();
    std::vector<argus::BenchmarkPoint> points_;

    // the benchmark runs on a worker thread; the flag lets the window stop it between sizes
    QFutureWatcher<std::vector<argus::BenchmarkPoint>> watcher_;
    std::shared_ptr<std::atomic<bool>> cancel_ = std::make_shared<std::atomic<bool>>(false);

    QPushButton* runButton_ = nullptr;
    QProgressBar* progress_ = nullptr;
    QLabel* result_ = nullptr;
    QFrame* chartCard_ = nullptr;
    QChartView* chartView_ = nullptr;
};
