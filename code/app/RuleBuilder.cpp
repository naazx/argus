#include "RuleBuilder.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QRegularExpression>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "DisplayText.h"
#include "argus/errors.h"
#include "argus/money.h"

namespace {

using Kind = argus::RuleNode::Kind;

constexpr int kKindRole = Qt::UserRole;
constexpr int kWeightRole = Qt::UserRole + 1;
constexpr int kThresholdRole = Qt::UserRole + 2;
constexpr int kAmountRole = Qt::UserRole + 3;

bool isGroup(Kind kind)
{
    return kind == Kind::AllOf || kind == Kind::AnyOf || kind == Kind::Weighted;
}

Kind kindOf(const QTreeWidgetItem* item)
{
    return static_cast<Kind>(item->data(0, kKindRole).toInt());
}

QString kindTitle(Kind kind)
{
    switch (kind) {
    case Kind::Threshold: return ruleTitle("Threshold");
    case Kind::Frequency: return ruleTitle("Frequency");
    case Kind::Deviation: return ruleTitle("Deviation");
    case Kind::Cycle: return ruleTitle("Cycle");
    case Kind::MinAmount: return RuleBuilder::tr("Amount at least");
    case Kind::AllOf: return RuleBuilder::tr("all (AND)");
    case Kind::AnyOf: return RuleBuilder::tr("any (OR)");
    case Kind::Weighted: return RuleBuilder::tr("weighted vote");
    }
    return {};
}

} // namespace

RuleBuilder::RuleBuilder(QWidget* parent)
    : QFrame(parent)
{
    setObjectName("card");

    auto* title = new QLabel(tr("Composite rules"), this);
    title->setProperty("role", "heading");
    auto* text = new QLabel(tr("A composite rule fires when its conditions agree: all of them (AND), any of them (OR) or a "
                               "weighted vote above a threshold. Conditions use the parameters of the simple rules above; "
                               "groups can be nested. Double-click a name, value or weight to change it."),
        this);
    text->setWordWrap(true);
    text->setProperty("role", "muted");

    tree_ = new QTreeWidget(this);
    tree_->setColumnCount(4);
    tree_->setHeaderLabels({tr("Rule or condition"), tr("Combines"), tr("Value"), tr("Weight")});
    tree_->header()->setSectionResizeMode(Name, QHeaderView::Stretch);
    tree_->header()->setStretchLastSection(false);
    tree_->setColumnWidth(Combines, 150);
    tree_->setColumnWidth(Value, 130);
    tree_->setColumnWidth(Weight, 80);
    tree_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tree_->setMinimumHeight(170);
    connect(tree_, &QTreeWidget::itemSelectionChanged, this, &RuleBuilder::updateButtons);
    connect(tree_, &QTreeWidget::itemChanged, this, &RuleBuilder::commitEdit);
    connect(tree_, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* item, int column) {
        const Kind kind = kindOf(item);
        const bool editable = (column == Name && isGroup(kind))
            || (column == Value && (kind == Kind::MinAmount || kind == Kind::Weighted))
            || (column == Weight && item->parent() != nullptr);
        if (editable)
            tree_->editItem(item, column);
    });

    auto* newRule = new QPushButton(tr("New Rule"), this);
    auto* newRuleMenu = new QMenu(newRule);
    for (Kind kind : {Kind::AllOf, Kind::AnyOf, Kind::Weighted})
        newRuleMenu->addAction(kindTitle(kind), this, [this, kind] { addRule(kind); });
    newRule->setMenu(newRuleMenu);

    addCondition_ = new QPushButton(tr("Add Condition"), this);
    auto* conditionMenu = new QMenu(addCondition_);
    for (Kind kind : {Kind::Threshold, Kind::Frequency, Kind::Deviation, Kind::Cycle, Kind::MinAmount})
        conditionMenu->addAction(kindTitle(kind), this, [this, kind] { addCondition(kind); });
    conditionMenu->addSeparator();
    for (Kind kind : {Kind::AllOf, Kind::AnyOf, Kind::Weighted})
        conditionMenu->addAction(tr("Group: %1").arg(kindTitle(kind)), this, [this, kind] { addCondition(kind); });
    addCondition_->setMenu(conditionMenu);

    remove_ = new QPushButton(tr("Remove"), this);
    connect(remove_, &QPushButton::clicked, this, &RuleBuilder::removeSelected);

    auto* buttons = new QHBoxLayout();
    buttons->addWidget(newRule);
    buttons->addWidget(addCondition_);
    buttons->addWidget(remove_);
    buttons->addStretch();

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(8);
    layout->addWidget(title);
    layout->addWidget(text);
    layout->addWidget(tree_, 1);
    layout->addLayout(buttons);

    updateButtons();
}

void RuleBuilder::setRules(const std::vector<argus::RuleNode>& rules)
{
    updating_ = true;
    tree_->clear();
    for (const argus::RuleNode& rule : rules)
        addNode(nullptr, rule);
    tree_->expandAll();
    updating_ = false;
    updateButtons();
}

std::vector<argus::RuleNode> RuleBuilder::rules() const
{
    std::vector<argus::RuleNode> result;
    for (int i = 0; i < tree_->topLevelItemCount(); ++i)
        result.push_back(nodeOf(tree_->topLevelItem(i)));
    return result;
}

QTreeWidgetItem* RuleBuilder::addNode(QTreeWidgetItem* parent, const argus::RuleNode& node)
{
    auto* item = parent != nullptr ? new QTreeWidgetItem(parent) : new QTreeWidgetItem(tree_);
    item->setFlags(item->flags() | Qt::ItemIsEditable);
    item->setData(0, kKindRole, static_cast<int>(node.kind));
    item->setData(0, kWeightRole, node.weight);
    item->setData(0, kThresholdRole, node.threshold);
    item->setData(0, kAmountRole, static_cast<qlonglong>(node.amount));
    if (node.isGroup())
        item->setText(Name, fromStd(node.name));
    refreshTexts(item);
    for (const argus::RuleNode& child : node.children)
        addNode(item, child);
    return item;
}

argus::RuleNode RuleBuilder::nodeOf(const QTreeWidgetItem* item) const
{
    argus::RuleNode node;
    node.kind = kindOf(item);
    node.weight = item->data(0, kWeightRole).toDouble();
    node.threshold = item->data(0, kThresholdRole).toDouble();
    node.amount = item->data(0, kAmountRole).toLongLong();
    if (node.isGroup())
        node.name = item->text(Name).trimmed().toStdString();
    for (int i = 0; i < item->childCount(); ++i)
        node.children.push_back(nodeOf(item->child(i)));
    return node;
}

void RuleBuilder::refreshTexts(QTreeWidgetItem* item)
{
    const bool wasUpdating = updating_;
    updating_ = true;
    const Kind kind = kindOf(item);
    if (!isGroup(kind))
        item->setText(Name, kindTitle(kind));
    item->setText(Combines, isGroup(kind) ? kindTitle(kind) : QString());
    if (kind == Kind::MinAmount)
        item->setText(Value, fromStd(argus::formatMoney(item->data(0, kAmountRole).toLongLong())));
    else if (kind == Kind::Weighted)
        item->setText(Value, tr("threshold %1").arg(item->data(0, kThresholdRole).toDouble(), 0, 'f', 2));
    else
        item->setText(Value, {});
    item->setText(Weight, item->parent() != nullptr ? QString::number(item->data(0, kWeightRole).toDouble()) : QString());
    updating_ = wasUpdating;
}

void RuleBuilder::commitEdit(QTreeWidgetItem* item, int column)
{
    if (updating_)
        return;
    const QString text = item->text(column).trimmed();
    const QString number = QString(text).remove(QRegularExpression("[^0-9.,]")).replace(',', '.');
    bool ok = true;
    if (column == Value && kindOf(item) == Kind::MinAmount) {
        try {
            item->setData(0, kAmountRole, static_cast<qlonglong>(argus::parseMoney(number.toStdString())));
        } catch (const argus::ValidationError&) {
            ok = false;
        }
    } else if (column == Value && kindOf(item) == Kind::Weighted) {
        const double threshold = number.toDouble(&ok);
        ok = ok && threshold > 0.0 && threshold <= 1.0;
        if (ok)
            item->setData(0, kThresholdRole, threshold);
    } else if (column == Weight) {
        const double weight = number.toDouble(&ok);
        ok = ok && weight > 0.0;
        if (ok)
            item->setData(0, kWeightRole, weight);
    } else if (column == Name && text.isEmpty()) {
        ok = false;
    }
    if (!ok && column == Name) {
        updating_ = true;
        item->setText(Name, tr("Rule"));
        updating_ = false;
    }
    refreshTexts(item);
}

void RuleBuilder::addRule(Kind kind)
{
    argus::RuleNode node;
    node.kind = kind;
    node.name = tr("New rule %1").arg(tree_->topLevelItemCount() + 1).toStdString();
    QTreeWidgetItem* item = addNode(nullptr, node);
    tree_->setCurrentItem(item);
}

void RuleBuilder::addCondition(Kind kind)
{
    QTreeWidgetItem* target = tree_->currentItem();
    if (target == nullptr)
        return;
    if (!isGroup(kindOf(target)))
        target = target->parent();

    argus::RuleNode node;
    node.kind = kind;
    if (kind == Kind::MinAmount)
        node.amount = 2'000 * 100;
    if (isGroup(kind))
        node.name = kindTitle(kind).toStdString();
    QTreeWidgetItem* item = addNode(target, node);
    target->setExpanded(true);
    tree_->setCurrentItem(item);
}

void RuleBuilder::removeSelected()
{
    delete tree_->currentItem();
    updateButtons();
}

void RuleBuilder::updateButtons()
{
    const bool selected = tree_->currentItem() != nullptr;
    addCondition_->setEnabled(selected);
    remove_->setEnabled(selected);
}
