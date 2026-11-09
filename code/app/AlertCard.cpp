#include "AlertCard.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include "DisplayText.h"
#include "argus/datetime.h"
#include "argus/money.h"

AlertCard::AlertCard(const argus::Transaction& transaction, const std::vector<argus::Finding>& findings, QWidget* parent)
    : QFrame(parent)
{
    setObjectName("alertCard");

    auto* title = new QLabel(QString("%1 · %2 · %3 → %4 · %5 ₴")
                                 .arg(fromStd(argus::formatTimestamp(transaction.timestamp())),
                                     fromStd(transaction.id()),
                                     transaction.from().empty() ? "—" : fromStd(transaction.from()),
                                     transaction.to().empty() ? "—" : fromStd(transaction.to()),
                                     fromStd(argus::formatMoney(transaction.amount()))),
        this);
    title->setObjectName("alertTitle");

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 8, 12, 8);
    layout->setSpacing(4);
    layout->addWidget(title);

    // Рядок на кожне правило: назва кольором тривоги, причина — звичайним приглушеним текстом.
    for (const argus::Finding& finding : findings) {
        auto* rule = new QLabel(fromStd(finding.ruleName), this);
        rule->setObjectName("alertRule");
        auto* reason = new QLabel(fromStd(finding.reason), this);
        reason->setProperty("role", "muted");
        reason->setWordWrap(true); // довга причина переноситься, а не розтягує стрічку вбік

        auto* row = new QHBoxLayout();
        row->setSpacing(8);
        row->addWidget(rule, 0, Qt::AlignTop);
        row->addWidget(reason, 1);
        layout->addLayout(row);
    }
}
