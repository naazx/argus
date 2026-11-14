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

class LivePage final : public QWidget, public argus::AnalysisObserver, public Themeable {
    Q_OBJECT

public:
    explicit LivePage(QWidget* parent = nullptr);

    void setSource(const argus::TransactionSet* data, const argus::RuleSettings& settings);

    void onTransactionAnalyzed(const argus::Transaction& transaction, const std::vector<argus::Finding>& findings) override;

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
    std::unique_ptr<argus::Analyzer> analyzer_;
    std::size_t next_ = 0;
    std::size_t alerts_ = 0;

    QTimer* timer_ = nullptr;
    QPushButton* startButton_ = nullptr;
    QPushButton* restartButton_ = nullptr;
    QSlider* speed_ = nullptr;
    QLabel* speedLabel_ = nullptr;
    QProgressBar* progress_ = nullptr;
    QLabel* counters_ = nullptr;
    QScrollArea* feed_ = nullptr;
    QVBoxLayout* feedLayout_ = nullptr;
    QLabel* emptyState_ = nullptr;
    int alertCards_ = 0;
};
