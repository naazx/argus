#include "TransactionTableModel.h"

#include <QColor>
#include <QStringList>

#include "argus/datetime.h"
#include "argus/money.h"

namespace {

QString typeTitle(argus::TransactionType type)
{
    switch (type) {
    case argus::TransactionType::Payment: return "оплата";
    case argus::TransactionType::Transfer: return "переказ";
    case argus::TransactionType::Withdrawal: return "зняття";
    case argus::TransactionType::Deposit: return "поповнення";
    }
    return {};
}

} // namespace

TransactionTableModel::TransactionTableModel(QObject* parent)
    : QAbstractTableModel(parent)
{
}

void TransactionTableModel::setSource(const argus::TransactionSet* data, const argus::Report* report)
{
    // beginResetModel/endResetModel кажуть усім view: «дані змінились повністю, забудьте
    // старі рядки й перечитайте все». Без цього таблиця показувала б застарілий вміст.
    beginResetModel();
    data_ = data;
    report_ = report;
    endResetModel();
}

const argus::Transaction* TransactionTableModel::transactionAt(int row) const
{
    if (data_ == nullptr || row < 0 || row >= rowCount())
        return nullptr;
    return &data_->transactions()[static_cast<std::size_t>(row)];
}

int TransactionTableModel::rowCount(const QModelIndex& parent) const
{
    // У таблиці немає вкладених рядків: дочірні елементи бувають лише в деревах, тому для
    // будь-якого дійсного parent рядків 0. Так вимагає документація Qt.
    if (parent.isValid() || data_ == nullptr)
        return 0;
    return static_cast<int>(data_->transactionCount());
}

int TransactionTableModel::columnCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

// Qt питає одну клітинку кілька разів з різними «ролями»: текст (DisplayRole), колір фону
// (BackgroundRole), підказка при наведенні (ToolTipRole), вирівнювання тощо. На ролі, яких
// ми не обробляємо, повертаємо порожній QVariant — Qt візьме значення за замовчуванням.
QVariant TransactionTableModel::data(const QModelIndex& index, int role) const
{
    const argus::Transaction* transaction = transactionAt(index.row());
    if (transaction == nullptr)
        return {};

    const bool suspicious = report_ != nullptr && report_->isSuspicious(transaction->id());
    switch (role) {
    case Qt::DisplayRole:
        return displayText(*transaction, index.column());
    case Qt::TextAlignmentRole:
        if (index.column() == Amount)
            return QVariant(Qt::AlignRight | Qt::AlignVCenter);
        return {};
    case Qt::BackgroundRole:
        // Напівпрозорий червоний: добре видно і на світлій, і на темній темі.
        if (suspicious)
            return QColor(255, 59, 48, 70);
        return {};
    case Qt::ToolTipRole:
        if (suspicious)
            return reasons(*transaction);
        return {};
    default:
        return {};
    }
}

QVariant TransactionTableModel::displayText(const argus::Transaction& transaction, int column) const
{
    switch (column) {
    case Id: return QString::fromStdString(transaction.id());
    case Time: return QString::fromStdString(argus::formatTimestamp(transaction.timestamp()));
    case From: return QString::fromStdString(transaction.from());
    case To: return QString::fromStdString(transaction.to());
    case Amount: return QString::fromStdString(argus::formatMoney(transaction.amount())) + " ₴";
    case Type: return typeTitle(transaction.type());
    case Rules: return ruleNames(transaction);
    default: return {};
    }
}

QVariant TransactionTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return {};
    switch (section) {
    case Id: return "ID";
    case Time: return "Час";
    case From: return "Від";
    case To: return "Кому";
    case Amount: return "Сума";
    case Type: return "Тип";
    case Rules: return "Спрацювали правила";
    default: return {};
    }
}

QString TransactionTableModel::ruleNames(const argus::Transaction& transaction) const
{
    if (report_ == nullptr)
        return {};
    QStringList names;
    for (const argus::Finding* finding : report_->findingsFor(transaction.id()))
        names << QString::fromStdString(finding->ruleName);
    return names.join(", ");
}

QString TransactionTableModel::reasons(const argus::Transaction& transaction) const
{
    QStringList lines;
    for (const argus::Finding* finding : report_->findingsFor(transaction.id()))
        lines << QString::fromStdString(finding->ruleName + ": " + finding->reason);
    return lines.join("\n");
}
