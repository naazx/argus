#include "TransactionsPage.h"

#include <QHeaderView>
#include <QPlainTextEdit>
#include <QSplitter>
#include <QStringList>
#include <QTableView>
#include <QVBoxLayout>

#include "DisplayText.h"
#include "TransactionTableModel.h"
#include "argus/datetime.h"
#include "argus/money.h"

TransactionsPage::TransactionsPage(QWidget* parent)
    : QWidget(parent)
{
    model_ = new TransactionTableModel(this);
    table_ = new QTableView(this);
    table_->setModel(model_);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->verticalHeader()->hide();
    table_->horizontalHeader()->setStretchLastSection(true);

    details_ = new QPlainTextEdit(this);
    details_->setReadOnly(true);
    details_->setPlaceholderText("Виберіть транзакцію, щоб побачити, чому вона підозріла.");

    // QSplitter — дві частини з роздільником, який користувач може тягнути мишкою.
    auto* splitter = new QSplitter(Qt::Vertical, this);
    splitter->addWidget(table_);
    splitter->addWidget(details_);
    splitter->setStretchFactor(0, 3); // таблиці втричі більше місця, ніж подробицям
    splitter->setStretchFactor(1, 1);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(splitter);

    // Модель виділення існує лише після setModel. Її сигнал currentRowChanged приходить
    // щоразу, коли користувач вибирає інший рядок (мишкою або стрілками).
    connect(table_->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &TransactionsPage::showDetails);
}

void TransactionsPage::setSource(
    const argus::TransactionSet* data, const argus::Report* report, const argus::Labels* labels)
{
    report_ = report;
    labels_ = labels;
    model_->setSource(data, report, labels);
    table_->resizeColumnsToContents();
    details_->clear();
}

void TransactionsPage::showDetails(const QModelIndex& current)
{
    const argus::Transaction* transaction = model_->transactionAt(current.row());
    if (transaction == nullptr || report_ == nullptr) {
        details_->clear();
        return;
    }

    QStringList lines;
    lines << QString("%1 · %2 · %3 ₴")
                 .arg(fromStd(transaction->id()), fromStd(argus::formatTimestamp(transaction->timestamp())),
                     fromStd(argus::formatMoney(transaction->amount())));
    lines << QString("Від: %1   Кому: %2")
                 .arg(transaction->from().empty() ? "—" : fromStd(transaction->from()),
                     transaction->to().empty() ? "—" : fromStd(transaction->to()));
    if (labels_ != nullptr && labels_->isFraud(transaction->id()))
        lines << "Насправді: шахрайство, сценарій «" + scenarioTitle(labels_->scenarioOf(transaction->id())) + "»";
    lines << "";

    const auto findings = report_->findingsFor(transaction->id());
    if (findings.empty())
        lines << "Жодне правило не спрацювало.";
    for (const argus::Finding* finding : findings) {
        lines << QString("• %1 (підозра %2%): %3")
                     .arg(fromStd(finding->ruleName))
                     .arg(qRound(finding->score * 100))
                     .arg(fromStd(finding->reason));
    }
    details_->setPlainText(lines.join("\n"));
}
