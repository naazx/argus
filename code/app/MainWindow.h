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

// Головне вікно: шапка з назвою і перемикачем теми, чотири картки-показники, нижче вкладки.
// Меню «Файл» відкриває папку з даними, приклад або генерує нові дані, зберігає дані, звіт
// (CSV / JSON) і налаштування правил (JSON); меню «Вигляд» — тема.
//
// Вікно володіє даними, результатом аналізу й мітками (unique_ptr), а вкладки лише на них дивляться.
class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    // Вибір користувача: конкретна тема або «як у системі».
    enum class ThemeChoice { Light, Dark, System };

    void createActions();
    QWidget* createCentralArea();
    QWidget* createHeader();

    // Реакції на дії користувача. У Qt їх з'єднують із сигналами через connect.
    void chooseFolder();
    void openSample();
    void generateData();
    void saveData();
    void saveReport();
    void openRuleSettings();
    void saveRuleSettings();

    // Завантажує accounts.csv і transactions.csv (і labels.csv, якщо є) з папки.
    // Помилки показує в діалогах, а не пропускає далі: програма не падає.
    void loadFolder(const QString& directory);

    // Аналізує набір і показує його в усіх вкладках. labels може бути nullptr.
    void showDataset(std::unique_ptr<argus::TransactionSet> data, std::unique_ptr<argus::Labels> labels,
        const QString& title);
    // Нові налаштування правил: перевірити, запам'ятати і заново проаналізувати поточні дані.
    void applySettings(const argus::RuleSettings& settings);
    // Роздати дані й результат вкладкам.
    void showResults(const argus::TransactionSet* data, const argus::Report* report, const argus::Labels* labels);
    void showLoadProblems(const std::vector<argus::ParseError>& problems);
    void updateSummary();

    // Тема: вибір зберігається між запусками (QSettings), «як у системі» стежить за macOS.
    void setThemeChoice(ThemeChoice choice);
    void applyCurrentTheme();
    Theme resolveTheme() const;

    std::unique_ptr<argus::TransactionSet> data_;
    std::unique_ptr<argus::Report> report_;
    std::unique_ptr<argus::Labels> labels_;
    argus::RuleSettings settings_; // з якими правилами аналізуємо; змінює вкладка «Правила»
    QString sourceTitle_;
    ThemeChoice themeChoice_ = ThemeChoice::System;

    // Віджети створюються з батьком і належать вікну: Qt видалить їх сам. Тут лише вказівники.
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

    // Сторінки, що самі перефарбовують графіки й таблиці. Вікно не знає, що саме кожна з них
    // робить у applyTheme, — лише викликає (поліморфізм через інтерфейс Themeable).
    std::vector<Themeable*> themeables_;
};
