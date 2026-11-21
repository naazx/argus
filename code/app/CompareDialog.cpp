#include "CompareDialog.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QTableWidget>
#include <QVBoxLayout>

#include "DisplayText.h"

namespace {

QString percent(const std::optional<argus::RuleQuality>& quality, double (argus::RuleQuality::*metric)() const)
{
    return quality ? QString("%1 %").arg(qRound(((*quality).*metric)() * 100)) : QString("—");
}

QListWidget* idList(const std::vector<std::string>& ids, const argus::Labels* labels, QWidget* parent)
{
    auto* list = new QListWidget(parent);
    for (const std::string& id : ids) {
        QString text = fromStd(id);
        if (labels != nullptr && labels->isFraud(id))
            text += "  ·  " + scenarioTitle(labels->scenarioOf(id));
        list->addItem(text);
    }
    return list;
}

} // namespace

CompareDialog::CompareDialog(
    const argus::RuleSetComparison& comparison, const argus::Labels* labels, const QString& otherName, QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Compare Rule Sets"));
    resize(720, 560);

    const QString current = tr("Current rules");
    auto* table = new QTableWidget(0, 2, this);
    table->setHorizontalHeaderLabels({current, otherName});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::NoSelection);

    const auto addRow = [table](const QString& name, const QString& a, const QString& b) {
        const int row = table->rowCount();
        table->insertRow(row);
        table->setVerticalHeaderItem(row, new QTableWidgetItem(name));
        for (int column = 0; column < 2; ++column) {
            auto* item = new QTableWidgetItem(column == 0 ? a : b);
            item->setTextAlignment(Qt::AlignCenter);
            table->setItem(row, column, item);
        }
    };
    addRow(tr("Suspicious"), QString::number(comparison.suspiciousA), QString::number(comparison.suspiciousB));
    addRow(tr("Found only here"), QString::number(comparison.onlyA.size()), QString::number(comparison.onlyB.size()));
    addRow(tr("Found by both"), QString::number(comparison.suspiciousBoth), QString::number(comparison.suspiciousBoth));
    if (comparison.qualityA) {
        addRow(tr("Precision"), percent(comparison.qualityA, &argus::RuleQuality::precision),
            percent(comparison.qualityB, &argus::RuleQuality::precision));
        addRow(tr("Recall"), percent(comparison.qualityA, &argus::RuleQuality::recall),
            percent(comparison.qualityB, &argus::RuleQuality::recall));
        addRow("F1", QString::number(comparison.qualityA->f1(), 'f', 2), QString::number(comparison.qualityB->f1(), 'f', 2));
    }
    table->setFixedHeight(table->horizontalHeader()->height() + table->rowCount() * table->verticalHeader()->defaultSectionSize() + 4);

    auto* onlyCurrent = new QLabel(tr("Found only by the current rules"), this);
    onlyCurrent->setProperty("role", "heading");
    auto* onlyOther = new QLabel(tr("Found only by %1").arg(otherName), this);
    onlyOther->setProperty("role", "heading");

    auto* lists = new QHBoxLayout();
    auto* left = new QVBoxLayout();
    left->addWidget(onlyCurrent);
    left->addWidget(idList(comparison.onlyA, labels, this));
    auto* right = new QVBoxLayout();
    right->addWidget(onlyOther);
    right->addWidget(idList(comparison.onlyB, labels, this));
    lists->addLayout(left);
    lists->addLayout(right);

    auto* hint = new QLabel(labels != nullptr ? tr("Fraudulent transactions show their scenario next to the id.")
                                              : tr("Open data with labels.csv or generate data to see precision and recall."),
        this);
    hint->setProperty("role", "muted");
    hint->setWordWrap(true);

    auto* close = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(close, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(12);
    layout->addWidget(table);
    layout->addLayout(lists, 1);
    layout->addWidget(hint);
    layout->addWidget(close);
}
