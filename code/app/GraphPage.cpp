#include "GraphPage.h"

#include <memory>

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include "TransferGraphView.h"
#include "argus/transfer_graph.h"

GraphPage::GraphPage(QWidget* parent)
    : QWidget(parent)
{
    auto* intro = new QLabel(tr("Accounts are nodes and transfers are arrows; thicker arrows carry more transfers. "
                                "Red marks suspicious transfers and the money cycles found by the cycle rule. "
                                "Hover an account for details, click it to see its transactions."),
        this);
    intro->setWordWrap(true);
    intro->setProperty("role", "muted");

    summary_ = new QLabel(this);
    legend_ = new QLabel(this);

    auto* card = new QFrame(this);
    card->setObjectName("card");
    view_ = new TransferGraphView(card);
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(4, 4, 4, 4);
    cardLayout->addWidget(view_);
    connect(view_, &TransferGraphView::accountClicked, this, &GraphPage::accountClicked);

    auto* top = new QHBoxLayout();
    top->addWidget(summary_);
    top->addStretch();
    top->addWidget(legend_);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(10);
    layout->addWidget(intro);
    layout->addLayout(top);
    layout->addWidget(card, 1);
}

void GraphPage::setSource(const argus::TransactionSet* data, const argus::Report* report)
{
    if (data == nullptr) {
        view_->setGraph(nullptr, nullptr);
        summary_->clear();
        return;
    }
    auto graph = std::make_unique<argus::TransferGraph>(*data, report);
    std::size_t cycleLinks = 0;
    for (const argus::GraphEdge& edge : graph->edges())
        cycleLinks += edge.inCycle ? 1 : 0;
    summary_->setText(tr("%1 accounts · %2 transfer links · %3 links in money cycles")
                          .arg(graph->nodes().size())
                          .arg(graph->edges().size())
                          .arg(cycleLinks));
    view_->setGraph(std::move(graph), data);
}

void GraphPage::applyTheme(const Theme& theme)
{
    view_->setTheme(theme);
    updateLegend(theme);
}

void GraphPage::updateLegend(const Theme& theme)
{
    const ThemeColors& c = theme.colors();
    const auto dot = [](const QColor& color, const QString& text) {
        return QString("<span style='color:%1'>●</span> %2").arg(color.name(), text);
    };
    legend_->setText(QStringList{dot(c.primary, tr("person")), dot(c.accent, tr("company")),
        dot(c.success, tr("merchant")), dot(c.danger, tr("suspicious or in a cycle"))}
                         .join("&nbsp;&nbsp;&nbsp;"));
}
