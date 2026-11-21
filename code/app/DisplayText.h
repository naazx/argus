#pragma once

#include <string>

#include <QString>

#include "argus/transaction.h"

QString typeTitle(argus::TransactionType type);

QString scenarioTitle(const std::string& scenario);

// Rule names come from the core in English; known ones are translated.
QString ruleTitle(const std::string& name);

// Finding reasons come from the core in English; known patterns are translated.
QString reasonText(const std::string& reason);

QString fromStd(const std::string& text);
