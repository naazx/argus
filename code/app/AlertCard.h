#pragma once

#include <vector>

#include <QFrame>

#include "argus/finding.h"
#include "argus/transaction.h"

// Картка однієї тривоги в стрічці живого режиму: заголовок з часом, id, рахунками і сумою,
// під ним — кожне правило, що спрацювало, і причина. Вигляд повністю задає таблиця стилів
// (#alertCard, #alertRule), тож при зміні теми картку не треба перефарбовувати вручну.
class AlertCard final : public QFrame {
    Q_OBJECT

public:
    AlertCard(const argus::Transaction& transaction, const std::vector<argus::Finding>& findings,
        QWidget* parent = nullptr);
};
