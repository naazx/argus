#pragma once

#include <string>

#include <QString>

#include "argus/transaction.h"

QString typeTitle(argus::TransactionType type);

QString scenarioTitle(const std::string& scenario);

QString fromStd(const std::string& text);
