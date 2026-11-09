#pragma once

#include <vector>

#include <QWidget>

#include "Theme.h"
#include "Themeable.h"
#include "argus/evaluator.h"

class QChartView;
class QFrame;
class QLabel;
class QTableWidget;

// Вкладка «Якість правил»: наскільки добре кожне правило знаходить шахрайство, якщо відомі
// правильні відповіді (labels.csv або згенеровані дані). Таблиця з точністю, повнотою і F1,
// стовпчикова діаграма і скільки транзакцій кожного сценарію знайдено.
class QualityPage final : public QWidget, public Themeable {
    Q_OBJECT

public:
    explicit QualityPage(QWidget* parent = nullptr);

    void showQuality(const std::vector<argus::RuleQuality>& quality, const std::vector<argus::ScenarioCoverage>& coverage);
    // Правильних відповідей немає — оцінювати нема з чим.
    void showNoLabels();

    // Графік малюється в кольорах теми, тож при зміні теми будуємо його заново з тих самих даних.
    void applyTheme(const Theme& theme) override;

private:
    void fillRulesTable(const std::vector<argus::RuleQuality>& quality);
    void fillScenariosTable(const std::vector<argus::ScenarioCoverage>& coverage);
    void showChart(const std::vector<argus::RuleQuality>& quality);

    Theme theme_ = Theme::light();
    std::vector<argus::RuleQuality> quality_; // останні показані дані — для перемальовування

    QLabel* hint_ = nullptr;
    QTableWidget* rules_ = nullptr;
    QTableWidget* scenarios_ = nullptr;
    QFrame* chartCard_ = nullptr;
    QChartView* chartView_ = nullptr;
};
