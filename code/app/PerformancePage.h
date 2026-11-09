#pragma once

#include <vector>

#include <QWidget>

#include "argus/frequency_benchmark.h"

class QChartView;
class QLabel;
class QPushButton;

// Вкладка «Швидкодія»: порівнює два способи правила частоти — ковзне вікно і наївний перегляд
// історії — на даних різного розміру і показує час на графіку.
class PerformancePage final : public QWidget {
    Q_OBJECT

public:
    explicit PerformancePage(QWidget* parent = nullptr);

private:
    void runBenchmark();
    void showResults(const std::vector<argus::BenchmarkPoint>& points);

    QPushButton* runButton_ = nullptr;
    QLabel* result_ = nullptr;
    QChartView* chartView_ = nullptr;
};
