#pragma once

#include <memory>
#include <vector>

#include <QMainWindow>
#include <QTranslator>

#include "Theme.h"
#include "argus/errors.h"
#include "argus/labels.h"
#include "argus/report.h"
#include "argus/rule_factory.h"
#include "argus/transaction_set.h"

class GraphPage;
class KpiCard;
class LivePage;
class PerformancePage;
class QAction;
class QLabel;
class QTabWidget;
class QToolBar;
class QualityPage;
class RulesPage;
class Themeable;
class TransactionsPage;

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    void generate(int seed);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    enum class ThemeChoice { Light, Dark, System };

    void buildUi();
    void retranslate();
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
    void loadRuleSettings(const QString& file);
    void compareRuleSets();

    // where the data on screen came from; the title is built again after a language switch
    struct Source {
        enum class Kind { None, Sample, Generated, Folder };
        Kind kind = Kind::None;
        int seed = 0;
        QString folder;
    };

    void loadFolder(const QString& directory, Source source = {Source::Kind::Folder, 0, {}});
    QString sourceTitle() const;

    void showDataset(std::unique_ptr<argus::TransactionSet> data, std::unique_ptr<argus::Labels> labels,
        Source source);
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
    Source source_;
    std::vector<QAction*> languageActions_;
    std::unique_ptr<QTranslator> translator_ = std::make_unique<QTranslator>();
    QObject* actionsOwner_ = nullptr;
    QToolBar* toolBar_ = nullptr;
    ThemeChoice themeChoice_ = ThemeChoice::System;

    QLabel* logo_ = nullptr;
    QLabel* subtitle_ = nullptr;
    KpiCard* totalCard_ = nullptr;
    KpiCard* suspiciousCard_ = nullptr;
    KpiCard* hitsCard_ = nullptr;
    KpiCard* qualityCard_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    TransactionsPage* transactionsPage_ = nullptr;
    GraphPage* graphPage_ = nullptr;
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
