#pragma once

#include <string>

#include <QString>

#include "argus/finding.h"
#include "argus/transaction.h"

QString typeTitle(argus::TransactionType type);

QString scenarioTitle(const std::string& scenario);

// Rule names come from the core in English; known ones are translated.
QString ruleTitle(const std::string& name);

// The reason of a finding in the UI language, built from its code and arguments.
QString reasonText(const argus::Finding& finding);

QString fromStd(const std::string& text);
