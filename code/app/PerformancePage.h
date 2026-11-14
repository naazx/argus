#pragma once

#include <vector>

#include <QWidget>

#include "Theme.h"
#include "Themeable.h"
#include "argus/frequency_benchmark.h"

class QChartView;
class QFrame;
class QLabel;
class QPushButton;

class PerformancePage final : public QWidget, public Themeable {
    Q_OBJECT

public:
    explicit PerformancePage(QWidget* parent = nullptr);

    void applyTheme(const Theme& theme) override;

private:
    void runBenchmark();
    void showResults(const std::vector<argus::BenchmarkPoint>& points);

    Theme theme_ = Theme::light();
    std::vector<argus::BenchmarkPoint> points_;

    QPushButton* runButton_ = nullptr;
    QLabel* result_ = nullptr;
    QFrame* chartCard_ = nullptr;
    QChartView* chartView_ = nullptr;
};
