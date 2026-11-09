#pragma once

#include <string>

#include <QString>

#include "argus/transaction.h"

// Українські назви для показу у вікні. Ядро зберігає службові назви латиницею
// (payment, card_testing), а людині показуємо зрозумілі.

QString typeTitle(argus::TransactionType type);

// «перевірка картки» для card_testing тощо; невідомий сценарій показується як є.
QString scenarioTitle(const std::string& scenario);

QString fromStd(const std::string& text);
