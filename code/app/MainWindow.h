#pragma once

#include <memory>
#include <vector>

#include <QMainWindow>

#include "argus/errors.h"
#include "argus/labels.h"
#include "argus/report.h"
#include "argus/rule_factory.h"
#include "argus/transaction_set.h"

class LivePage;
class QLabel;
class QTabWidget;
class PerformancePage;
class QualityPage;
class RulesPage;
class TransactionsPage;

// Головне вікно: зверху зведення, нижче вкладки. Меню «Файл» відкриває папку з даними,
// приклад або генерує нові дані, зберігає дані, звіт (CSV / JSON) і налаштування правил (JSON).
//
// Вікно володіє даними, результатом аналізу й мітками (unique_ptr), а вкладки лише на них дивляться.
class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    void createActions();
    QWidget* createCentralArea();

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

    std::unique_ptr<argus::TransactionSet> data_;
    std::unique_ptr<argus::Report> report_;
    std::unique_ptr<argus::Labels> labels_;
    argus::RuleSettings settings_; // з якими правилами аналізуємо; змінює вкладка «Правила»

    // Віджети створюються з батьком і належать вікну: Qt видалить їх сам. Тут лише вказівники.
    QLabel* summary_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    TransactionsPage* transactionsPage_ = nullptr;
    LivePage* livePage_ = nullptr;
    RulesPage* rulesPage_ = nullptr;
    QualityPage* qualityPage_ = nullptr;
    PerformancePage* performancePage_ = nullptr;
};
