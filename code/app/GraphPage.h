#pragma once

#include <QWidget>

#include "Themeable.h"
#include "argus/report.h"
#include "argus/transaction_set.h"

class QLabel;
class TransferGraphView;

// The "Transfers" tab: who sends money to whom, with cycles highlighted.
class GraphPage final : public QWidget, public Themeable {
    Q_OBJECT

public:
    explicit GraphPage(QWidget* parent = nullptr);

    void setSource(const argus::TransactionSet* data, const argus::Report* report);
    void applyTheme(const Theme& theme) override;

signals:
    void accountClicked(const QString& id);

private:
    void updateLegend(const Theme& theme);

    TransferGraphView* view_ = nullptr;
    QLabel* summary_ = nullptr;
    QLabel* legend_ = nullptr;
};
