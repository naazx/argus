#include "DisplayText.h"

QString typeTitle(argus::TransactionType type)
{
    switch (type) {
    case argus::TransactionType::Payment: return "оплата";
    case argus::TransactionType::Transfer: return "переказ";
    case argus::TransactionType::Withdrawal: return "зняття";
    case argus::TransactionType::Deposit: return "поповнення";
    }
    return {};
}

QString scenarioTitle(const std::string& scenario)
{
    if (scenario == "card_testing")
        return "перевірка картки";
    if (scenario == "account_takeover")
        return "захоплення рахунку";
    if (scenario == "money_mule")
        return "дроп";
    if (scenario == "cycle_laundering")
        return "карусель";
    return fromStd(scenario);
}

QString fromStd(const std::string& text)
{
    return QString::fromStdString(text);
}
