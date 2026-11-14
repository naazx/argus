#pragma once

#include <vector>

#include <QFrame>

#include "argus/finding.h"
#include "argus/transaction.h"

class AlertCard final : public QFrame {
    Q_OBJECT

public:
    AlertCard(const argus::Transaction& transaction, const std::vector<argus::Finding>& findings,
        QWidget* parent = nullptr);
};
