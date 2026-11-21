#pragma once

#include <vector>

#include <QFrame>

#include "argus/rule_factory.h"

class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

// Edits composite rules as trees: AND / OR / weighted groups with simple rules as conditions.
class RuleBuilder final : public QFrame {
    Q_OBJECT

public:
    explicit RuleBuilder(QWidget* parent = nullptr);

    void setRules(const std::vector<argus::RuleNode>& rules);
    std::vector<argus::RuleNode> rules() const;

private:
    enum Column { Name, Combines, Value, Weight };

    QTreeWidgetItem* addNode(QTreeWidgetItem* parent, const argus::RuleNode& node);
    argus::RuleNode nodeOf(const QTreeWidgetItem* item) const;
    void addRule(argus::RuleNode::Kind kind);
    void addCondition(argus::RuleNode::Kind kind);
    void removeSelected();
    void updateButtons();
    void refreshTexts(QTreeWidgetItem* item);
    void commitEdit(QTreeWidgetItem* item, int column);

    QTreeWidget* tree_ = nullptr;
    QPushButton* addCondition_ = nullptr;
    QPushButton* remove_ = nullptr;
    bool updating_ = false;
};
