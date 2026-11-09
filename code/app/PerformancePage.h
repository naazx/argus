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

// Вкладка «Швидкодія»: порівнює два способи правила частоти — ковзне вікно і наївний перегляд
// історії — на даних різного розміру і показує час на графіку.
class PerformancePage final : public QWidget, public Themeable {
    Q_OBJECT

public:
    explicit PerformancePage(QWidget* parent = nullptr);

    void applyTheme(const Theme& theme) override;

private:
    void runBenchmark();
    void showResults(const std::vector<argus::BenchmarkPoint>& points);

    Theme theme_ = Theme::light();
    std::vector<argus::BenchmarkPoint> points_; // останній замір — щоб перемалювати в новій темі

    QPushButton* runButton_ = nullptr;
    QLabel* result_ = nullptr;
    QFrame* chartCard_ = nullptr;
    QChartView* chartView_ = nullptr;
};
