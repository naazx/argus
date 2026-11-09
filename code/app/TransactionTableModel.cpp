#include "TransactionTableModel.h"

#include <QColor>
#include <QPainter>
#include <QPixmap>
#include <QStringList>

#include "DisplayText.h"
#include "argus/datetime.h"
#include "argus/money.h"

namespace {

QIcon makeDot(const QColor& color)
{
    QPixmap pixmap(16, 16); // 8×8 точок на Retina-екрані
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawEllipse(QRectF(3, 3, 10, 10));
    painter.end();
    pixmap.setDevicePixelRatio(2.0);
    return QIcon(pixmap);
}

} // namespace

TransactionTableModel::TransactionTableModel(QObject* parent)
    : QAbstractTableModel(parent)
{
    // tnum — «табличні цифри»: усі цифри однакової ширини, тож суми й час стоять рівним стовпчиком.
    numberFont_.setFeature(QFont::Tag("tnum"), 1);
    dangerDot_ = makeDot(danger_);
}

void TransactionTableModel::setColors(const QColor& suspiciousBackground, const QColor& danger, const QColor& accent)
{
    suspiciousBackground_ = suspiciousBackground;
    danger_ = danger;
    accent_ = accent;
    dangerDot_ = makeDot(danger_);
    // Дані ті самі, змінився лише вигляд: dataChanged по всій таблиці для «кольорових» ролей
    // перемальовує рядки, не скидаючи вибраний рядок (на відміну від beginResetModel).
    if (rowCount() > 0) {
        emit dataChanged(index(0, 0), index(rowCount() - 1, ColumnCount - 1),
            {Qt::BackgroundRole, Qt::ForegroundRole, Qt::DecorationRole});
    }
}

void TransactionTableModel::setSource(
    const argus::TransactionSet* data, const argus::Report* report, const argus::Labels* labels)
{
    // beginResetModel/endResetModel кажуть усім view: «дані змінились повністю, забудьте
    // старі рядки й перечитайте все». Без цього таблиця показувала б застарілий вміст.
    beginResetModel();
    data_ = data;
    report_ = report;
    labels_ = labels;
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
        if (suspicious)
            return suspiciousBackground_;
        return {};
    case Qt::DecorationRole:
        // Крапка біля id — друга ознака підозрілого рядка, крім фону; а назви правил у колонці
        // «Спрацювали правила» — третя, текстова: сенс не тримається на самому кольорі.
        if (suspicious && index.column() == Id)
            return dangerDot_;
        return {};
    case Qt::ForegroundRole:
        if (suspicious && index.column() == Rules)
            return danger_;
        if (index.column() == Scenario)
            return accent_;
        return {};
    case Qt::FontRole:
        if (index.column() == Time || index.column() == Amount)
            return numberFont_;
        return {};
    case SuspiciousRole:
        return suspicious;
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
    case Id: return fromStd(transaction.id());
    case Time: return fromStd(argus::formatTimestamp(transaction.timestamp()));
    case From: return fromStd(transaction.from());
    case To: return fromStd(transaction.to());
    case Amount: return fromStd(argus::formatMoney(transaction.amount())) + " ₴";
    case Type: return typeTitle(transaction.type());
    case Rules: return ruleNames(transaction);
    case Scenario: return labels_ == nullptr ? QString() : scenarioTitle(labels_->scenarioOf(transaction.id()));
    default: return {};
    }
}

QVariant TransactionTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal)
        return {};
    // Заголовок «Сума» праворуч — над числами, вирівняними праворуч.
    if (role == Qt::TextAlignmentRole)
        return QVariant((section == Amount ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignVCenter);
    if (role != Qt::DisplayRole)
        return {};
    switch (section) {
    case Id: return "ID";
    case Time: return "Час";
    case From: return "Від";
    case To: return "Кому";
    case Amount: return "Сума";
    case Type: return "Тип";
    case Rules: return "Спрацювали правила";
    case Scenario: return "Насправді";
    default: return {};
    }
}

QString TransactionTableModel::ruleNames(const argus::Transaction& transaction) const
{
    if (report_ == nullptr)
        return {};
    QStringList names;
    for (const argus::Finding* finding : report_->findingsFor(transaction.id()))
        names << fromStd(finding->ruleName);
    return names.join(", ");
}

QString TransactionTableModel::reasons(const argus::Transaction& transaction) const
{
    QStringList lines;
    for (const argus::Finding* finding : report_->findingsFor(transaction.id()))
        lines << fromStd(finding->ruleName + ": " + finding->reason);
    return lines.join("\n");
}
