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
    model_ = new TransactionTableModel(this);
    // Ланцюжок: модель → фільтр → таблиця. Таблиця бачить лише рядки, які пропустив фільтр.
    filter_ = new TransactionFilterModel(this);
    filter_->setSourceModel(model_);

    search_ = new QLineEdit(this);
    search_->setPlaceholderText("Пошук за ID або рахунком");
    search_->setClearButtonEnabled(true); // хрестик, що очищує поле
    search_->setMaximumWidth(320);
    onlySuspicious_ = new QCheckBox("Лише підозрілі", this);
    shown_ = new QLabel(this);
    shown_->setProperty("role", "muted");

    // textChanged приходить на кожну літеру — фільтр оновлюється одразу, поки користувач друкує.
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
    table_->verticalHeader()->setDefaultSectionSize(34); // висота рядка: щільно, але читабельно
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table_->horizontalHeader()->setHighlightSections(false);

    details_ = new QTextEdit(this);
    details_->setReadOnly(true);
    details_->setPlaceholderText("Виберіть транзакцію, щоб побачити, чому вона підозріла.");

    // QSplitter — дві частини з роздільником, який користувач може тягнути мишкою.
    auto* splitter = new QSplitter(Qt::Vertical, this);
    splitter->addWidget(table_);
    splitter->addWidget(details_);
    splitter->setStretchFactor(0, 3); // таблиці втричі більше місця, ніж подробицям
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
    // Ширина за вмістом плюс «повітря» між колонками: щільно, але не злипається.
    table_->resizeColumnsToContents();
    for (int column = 0; column < model_->columnCount(); ++column)
        table_->setColumnWidth(column, table_->columnWidth(column) + 28);
    // Назви кількох правил бувають довгими; повний перелік — у підказці й картці подробиць.
    table_->setColumnWidth(TransactionTableModel::Rules, qMin(table_->columnWidth(TransactionTableModel::Rules), 300));
    details_->clear();
    updateShownCount();
}

void TransactionsPage::applyTheme(const Theme& theme)
{
    theme_ = theme;
    const ThemeColors& c = theme.colors();
    model_->setColors(c.dangerSoft, c.danger, c.accent);
    // Іконка лупи всередині поля пошуку — дія, що лише показує картинку зліва.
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
    shown_->setText(QString("Показано %1 з %2").arg(filter_->rowCount()).arg(model_->rowCount()));
}

void TransactionsPage::showDetails(const QModelIndex& current)
{
    // current — індекс у фільтрі; mapToSource перекладає його на рядок справжньої моделі.
    const argus::Transaction* transaction = model_->transactionAt(filter_->mapToSource(current).row());
    if (transaction == nullptr || report_ == nullptr) {
        details_->clear();
        return;
    }

    // Подробиці — невеликий HTML: QTextEdit уміє показувати жирний текст, кольори і списки.
    const ThemeColors& c = theme_.colors();
    const QString muted = c.textMuted.name();
    QString html = QString("<div style='font-size:15px; font-weight:600'>%1 · %2 ₴</div>")
                       .arg(fromStd(transaction->id()).toHtmlEscaped(),
                           fromStd(argus::formatMoney(transaction->amount())));
    html += QString("<div style='color:%1'>%2 · %3 · від %4 до %5</div>")
                .arg(muted, fromStd(argus::formatTimestamp(transaction->timestamp())), typeTitle(transaction->type()),
                    transaction->from().empty() ? "—" : fromStd(transaction->from()).toHtmlEscaped(),
                    transaction->to().empty() ? "—" : fromStd(transaction->to()).toHtmlEscaped());
    if (labels_ != nullptr && labels_->isFraud(transaction->id())) {
        html += QString("<div style='color:%1; margin-top:4px'>Насправді: шахрайство, сценарій «%2»</div>")
                    .arg(c.accent.name(), scenarioTitle(labels_->scenarioOf(transaction->id())));
    }

    const auto findings = report_->findingsFor(transaction->id());
    if (findings.empty()) {
        html += QString("<p style='color:%1'>Жодне правило не спрацювало.</p>").arg(c.success.name());
    } else {
        html += "<ul style='margin-left:-24px'>";
        for (const argus::Finding* finding : findings) {
            html += QString("<li style='margin-top:6px'><b style='color:%1'>%2</b> "
                            "<span style='color:%3'>· підозра %4%</span><br>%5</li>")
                        .arg(c.danger.name(), fromStd(finding->ruleName).toHtmlEscaped(), muted)
                        .arg(qRound(finding->score * 100))
                        .arg(fromStd(finding->reason).toHtmlEscaped());
        }
        html += "</ul>";
    }
    details_->setHtml(html);
}
