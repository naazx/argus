#pragma once

#include <memory>
#include <vector>

#include <QMainWindow>

#include "Theme.h"
#include "argus/errors.h"
#include "argus/labels.h"
#include "argus/report.h"
#include "argus/rule_factory.h"
#include "argus/transaction_set.h"

class KpiCard;
class LivePage;
class PerformancePage;
class QAction;
class QLabel;
class QTabWidget;
class QualityPage;
class RulesPage;
class Themeable;
class TransactionsPage;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    void generate(int seed);

private:
    enum class ThemeChoice { Light, Dark, System };

    void createActions();
    QWidget* createCentralArea();
    QWidget* createHeader();

    void chooseFolder();
    void openSample();
    void generateData();
    void saveData();
    void saveReport();
    void openRuleSettings();
    void saveRuleSettings();

    void loadFolder(const QString& directory, const QString& title = {});

    void showDataset(std::unique_ptr<argus::TransactionSet> data, std::unique_ptr<argus::Labels> labels,
        const QString& title);
    void applySettings(const argus::RuleSettings& settings);
    void showResults(const argus::TransactionSet* data, const argus::Report* report, const argus::Labels* labels);
    void showLoadProblems(const std::vector<argus::ParseError>& problems);
    void updateSummary();

    void setLanguage(const QString& code);
    void setThemeChoice(ThemeChoice choice);
    void applyCurrentTheme();
    Theme resolveTheme() const;

    std::unique_ptr<argus::TransactionSet> data_;
    std::unique_ptr<argus::Report> report_;
    std::unique_ptr<argus::Labels> labels_;
    argus::RuleSettings settings_;
    QString sourceTitle_;
    std::vector<QAction*> languageActions_;
    ThemeChoice themeChoice_ = ThemeChoice::System;

    QLabel* logo_ = nullptr;
    QLabel* subtitle_ = nullptr;
    KpiCard* totalCard_ = nullptr;
    KpiCard* suspiciousCard_ = nullptr;
    KpiCard* hitsCard_ = nullptr;
    KpiCard* qualityCard_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    TransactionsPage* transactionsPage_ = nullptr;
    LivePage* livePage_ = nullptr;
    RulesPage* rulesPage_ = nullptr;
    QualityPage* qualityPage_ = nullptr;
    PerformancePage* performancePage_ = nullptr;

    QAction* openFolderAction_ = nullptr;
    QAction* openSampleAction_ = nullptr;
    QAction* generateAction_ = nullptr;
    QAction* saveReportAction_ = nullptr;
    QAction* lightAction_ = nullptr;
    QAction* darkAction_ = nullptr;
    QAction* systemAction_ = nullptr;

    std::vector<Themeable*> themeables_;
};
