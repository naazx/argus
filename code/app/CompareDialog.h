#pragma once

#include <QDialog>

#include "argus/labels.h"
#include "argus/rule_set_comparison.h"

// Shows what the current rules and other rule settings find on the same data.
class CompareDialog final : public QDialog {
    Q_OBJECT

public:
    CompareDialog(const argus::RuleSetComparison& comparison, const argus::Labels* labels, const QString& otherName,
        QWidget* parent = nullptr);
};
