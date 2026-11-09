#pragma once

#include <vector>

#include <QWidget>

#include "argus/evaluator.h"

class QChartView;
class QLabel;
class QTableWidget;

// Вкладка «Якість правил»: наскільки добре кожне правило знаходить шахрайство, якщо відомі
// правильні відповіді (labels.csv або згенеровані дані). Таблиця з точністю, повнотою і F1,
// стовпчикова діаграма і скільки транзакцій кожного сценарію знайдено.
class QualityPage final : public QWidget {
    Q_OBJECT

public:
    explicit QualityPage(QWidget* parent = nullptr);

    void showQuality(const std::vector<argus::RuleQuality>& quality, const std::vector<argus::ScenarioCoverage>& coverage);
    // Правильних відповідей немає — оцінювати нема з чим.
    void showNoLabels();

private:
    void fillRulesTable(const std::vector<argus::RuleQuality>& quality);
    void fillScenariosTable(const std::vector<argus::ScenarioCoverage>& coverage);
    void showChart(const std::vector<argus::RuleQuality>& quality);

    QLabel* hint_ = nullptr;
    QTableWidget* rules_ = nullptr;
    QTableWidget* scenarios_ = nullptr;
    QChartView* chartView_ = nullptr;
};
