#pragma once

#include <memory>
#include <vector>

#include <QMainWindow>

#include "argus/errors.h"
#include "argus/report.h"
#include "argus/transaction_set.h"

class QLabel;
class QModelIndex;
class QPlainTextEdit;
class QTableView;
class TransactionTableModel;

// Головне вікно: зверху зведення, посередині таблиця транзакцій з підсвіткою підозрілих,
// знизу подробиці вибраної транзакції. Меню «Файл» відкриває папку з даними або приклад.
//
// Вікно володіє даними і результатом аналізу (unique_ptr), а модель таблиці лише на них дивиться.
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
    void showDetails(const QModelIndex& current);

    // Завантажує accounts.csv і transactions.csv з папки й одразу аналізує.
    // Помилки показує в діалогах, а не пропускає далі: програма не падає.
    void loadFolder(const QString& directory);
    void showLoadProblems(const std::vector<argus::ParseError>& problems);
    void updateSummary();

    std::unique_ptr<argus::TransactionSet> data_;
    std::unique_ptr<argus::Report> report_;

    // Віджети створюються з батьком і належать вікну: Qt видалить їх сам. Тут лише вказівники.
    TransactionTableModel* model_ = nullptr;
    QTableView* table_ = nullptr;
    QLabel* summary_ = nullptr;
    QPlainTextEdit* details_ = nullptr;
};
