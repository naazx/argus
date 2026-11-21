#include "TransactionsPage.h"

#include <QAction>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QSplitter>
#include <QStringList>
#include <QTableView>
#include <QTextEdit>
#include <QVBoxLayout>

#include "DisplayText.h"
#include "TransactionFilterModel.h"
#include "TransactionTableModel.h"
#include "argus/datetime.h"
#include "argus/money.h"

TransactionsPage::TransactionsPage(QWidget* parent)
    : QWidget(parent)
{
    model_ = new TransactionTableModel(this); // parent is this, so Qt deletes it
    filter_ = new TransactionFilterModel(this);
    filter_->setSourceModel(model_);

    search_ = new QLineEdit(this);
    search_->setPlaceholderText(tr("Search by ID or account"));
    search_->setClearButtonEnabled(true);
    search_->setMaximumWidth(320);
    onlySuspicious_ = new QCheckBox(tr("Suspicious only"), this);
    shown_ = new QLabel(this);
    shown_->setProperty("role", "muted");

    connect(search_, &QLineEdit::textChanged, this, [this](const QString& text) {
        filter_->setSearchText(text);
        updateShownCount();
    });
    connect(onlySuspicious_, &QCheckBox::toggled, this, [this](bool checked) {
        filter_->setOnlySuspicious(checked);
        updateShownCount();
    });

    table_ = new QTableView(this);
    table_->setModel(filter_);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setShowGrid(false);
    table_->setWordWrap(false);
    table_->verticalHeader()->hide();
    table_->verticalHeader()->setDefaultSectionSize(34);
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table_->horizontalHeader()->setHighlightSections(false);

    details_ = new QTextEdit(this);
    details_->setReadOnly(true);
    details_->setPlaceholderText(tr("Select a transaction to see why it is suspicious."));

    auto* splitter = new QSplitter(Qt::Vertical, this);
    splitter->addWidget(table_);
    splitter->addWidget(details_);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 1);
    splitter->setHandleWidth(12);

    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(12);
    toolbar->addWidget(search_, 1);
    toolbar->addWidget(onlySuspicious_);
    toolbar->addStretch();
    toolbar->addWidget(shown_);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);
    layout->addLayout(toolbar);
    layout->addWidget(splitter, 1);

    connect(table_->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &TransactionsPage::showDetails);
}

void TransactionsPage::setSource(
    const argus::TransactionSet* data, const argus::Report* report, const argus::Labels* labels)
{
    report_ = report;
    labels_ = labels;
    model_->setSource(data, report, labels);
    table_->resizeColumnsToContents();
    for (int column = 0; column < model_->columnCount(); ++column)
        table_->setColumnWidth(column, table_->columnWidth(column) + 28);
    table_->setColumnWidth(TransactionTableModel::Rules, qMin(table_->columnWidth(TransactionTableModel::Rules), 300));
    details_->clear();
    updateShownCount();
}

void TransactionsPage::applyTheme(const Theme& theme)
{
    theme_ = theme;
    const ThemeColors& c = theme.colors();
    model_->setColors(c.dangerSoft, c.danger, c.accent);
    const QList<QAction*> actions = search_->actions();
    for (QAction* action : actions) {
        if (action->objectName() == "searchIcon")
            delete action;
    }
    QAction* icon = search_->addAction(theme.icon("search", c.textMuted), QLineEdit::LeadingPosition);
    icon->setObjectName("searchIcon");
    showDetails(table_->currentIndex());
}

void TransactionsPage::updateShownCount()
{
    shown_->setText(tr("Showing %1 of %2").arg(filter_->rowCount()).arg(model_->rowCount()));
}

void TransactionsPage::showDetails(const QModelIndex& current)
{
    const argus::Transaction* transaction = model_->transactionAt(filter_->mapToSource(current).row());
    if (transaction == nullptr || report_ == nullptr) {
        details_->clear();
        return;
    }

    const ThemeColors& c = theme_.colors();
    const QString muted = c.textMuted.name();
    QString html = tr("<div style='font-size:15px; font-weight:600'>%1 · %2</div>")
                       .arg(fromStd(transaction->id()).toHtmlEscaped(),
                           fromStd(argus::formatMoney(transaction->amount())));
    html += tr("<div style='color:%1'>%2 · %3 · from %4 to %5</div>")
                .arg(muted, fromStd(argus::formatTimestamp(transaction->timestamp())), typeTitle(transaction->type()),
                    transaction->from().empty() ? "—" : fromStd(transaction->from()).toHtmlEscaped(),
                    transaction->to().empty() ? "—" : fromStd(transaction->to()).toHtmlEscaped());
    if (labels_ != nullptr && labels_->isFraud(transaction->id())) {
        html += tr("<div style='color:%1; margin-top:4px'>Actually: fraud, scenario '%2'</div>")
                    .arg(c.accent.name(), scenarioTitle(labels_->scenarioOf(transaction->id())));
    }

    const auto findings = report_->findingsFor(transaction->id());
    if (findings.empty()) {
        html += tr("<p style='color:%1'>No rule fired.</p>").arg(c.success.name());
    } else {
        html += "<ul style='margin-left:-24px'>";
        for (const argus::Finding* finding : findings) {
            html += tr("<li style='margin-top:6px'><b style='color:%1'>%2</b> "
                               "<span style='color:%3'>· suspicion %4%</span><br>%5</li>")
                        .arg(c.danger.name(), ruleTitle(finding->ruleName).toHtmlEscaped(), muted)
                        .arg(qRound(finding->score * 100))
                        .arg(reasonText(*finding).toHtmlEscaped());
        }
        html += "</ul>";
    }
    details_->setHtml(html);
}

void TransactionsPage::showAccount(const QString& id)
{
    onlySuspicious_->setChecked(false);
    search_->setText(id);
}
