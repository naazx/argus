#pragma once

#include <cstddef>
#include <memory>

#include <QWidget>

#include "Theme.h"
#include "Themeable.h"
#include "argus/analysis_observer.h"
#include "argus/analyzer.h"
#include "argus/rule_factory.h"
#include "argus/transaction_set.h"

class QLabel;
class QProgressBar;
class QPushButton;
class QScrollArea;
class QSlider;
class QTimer;
class QVBoxLayout;

// Вкладка «Живий режим»: транзакції приходять по одній, як у справжньому банку, а підозрілі
// одразу з'являються у стрічці тривог.
//
// Сторінка — одночасно віджет Qt і спостерігач аналізатора: наслідує QWidget (клас) і
// інтерфейси AnalysisObserver та Themeable. Множинне наслідування від одного класу й
// інтерфейсів — звичайна практика в C++, так само як `extends` + `implements` у Java.
class LivePage final : public QWidget, public argus::AnalysisObserver, public Themeable {
    Q_OBJECT

public:
    explicit LivePage(QWidget* parent = nullptr);

    // Нові дані або нові правила: зупинити, скинути і чекати «Старт».
    // data — без володіння, має жити, доки сторінка його показує; може бути nullptr.
    void setSource(const argus::TransactionSet* data, const argus::RuleSettings& settings);

    // AnalysisObserver: Analyzer викликає це після кожної транзакції.
    void onTransactionAnalyzed(const argus::Transaction& transaction, const std::vector<argus::Finding>& findings) override;

    // Themeable: кольори тривог у стрічці й іконки кнопок.
    void applyTheme(const Theme& theme) override;

private:
    void toggleRunning();
    void restart();
    void step();
    void updateSpeed();
    void updateCounters();
    void stop();
    void updateStartButton();
    void addAlert(const argus::Transaction& transaction, const std::vector<argus::Finding>& findings);
    void clearAlerts();

    Theme theme_ = Theme::light();
    const argus::TransactionSet* data_ = nullptr;
    argus::RuleSettings settings_;
    std::unique_ptr<argus::Analyzer> analyzer_; // власний аналізатор живого режиму
    std::size_t next_ = 0;                      // номер наступної транзакції в data_
    std::size_t alerts_ = 0;

    QTimer* timer_ = nullptr;
    QPushButton* startButton_ = nullptr;
    QPushButton* restartButton_ = nullptr;
    QSlider* speed_ = nullptr;
    QLabel* speedLabel_ = nullptr;
    QProgressBar* progress_ = nullptr;
    QLabel* counters_ = nullptr;
    // Стрічка тривог: прокручувана область, усередині — стовпчик карток AlertCard.
    QScrollArea* feed_ = nullptr;
    QVBoxLayout* feedLayout_ = nullptr;
    QLabel* emptyState_ = nullptr;
    int alertCards_ = 0;
};
