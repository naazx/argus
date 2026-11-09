#pragma once

#include <cstddef>
#include <memory>

#include <QWidget>

#include "argus/analysis_observer.h"
#include "argus/analyzer.h"
#include "argus/rule_factory.h"
#include "argus/transaction_set.h"

class QLabel;
class QListWidget;
class QProgressBar;
class QPushButton;
class QSlider;
class QTimer;

// Вкладка «Живий режим»: транзакції приходять по одній, як у справжньому банку, а підозрілі
// одразу з'являються у стрічці тривог.
//
// Сторінка — одночасно віджет Qt і спостерігач аналізатора: наслідує QWidget (клас) і
// AnalysisObserver (інтерфейс). Множинне наслідування від одного класу і інтерфейсів —
// звичайна практика в C++, так само як `extends` + `implements` у Java.
class LivePage final : public QWidget, public argus::AnalysisObserver {
    Q_OBJECT

public:
    explicit LivePage(QWidget* parent = nullptr);

    // Нові дані або нові правила: зупинити, скинути і чекати «Старт».
    // data — без володіння, має жити, доки сторінка його показує; може бути nullptr.
    void setSource(const argus::TransactionSet* data, const argus::RuleSettings& settings);

    // AnalysisObserver: Analyzer викликає це після кожної транзакції.
    void onTransactionAnalyzed(const argus::Transaction& transaction, const std::vector<argus::Finding>& findings) override;

private:
    void toggleRunning();
    void restart();
    void step();
    void updateSpeed();
    void updateCounters();
    void stop();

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
    QListWidget* feed_ = nullptr;
};
