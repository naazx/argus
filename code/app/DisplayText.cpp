#include "DisplayText.h"

#include <QCoreApplication>
#include <QStringList>

QString typeTitle(argus::TransactionType type)
{
    switch (type) {
    case argus::TransactionType::Payment: return QCoreApplication::translate("DisplayText", "payment");
    case argus::TransactionType::Transfer: return QCoreApplication::translate("DisplayText", "transfer");
    case argus::TransactionType::Withdrawal: return QCoreApplication::translate("DisplayText", "withdrawal");
    case argus::TransactionType::Deposit: return QCoreApplication::translate("DisplayText", "deposit");
    }
    return {};
}

QString scenarioTitle(const std::string& scenario)
{
    if (scenario == "card_testing")
        return QCoreApplication::translate("DisplayText", "card testing");
    if (scenario == "account_takeover")
        return QCoreApplication::translate("DisplayText", "account takeover");
    if (scenario == "money_mule")
        return QCoreApplication::translate("DisplayText", "money mule");
    if (scenario == "cycle_laundering")
        return QCoreApplication::translate("DisplayText", "carousel");
    return fromStd(scenario);
}

QString ruleTitle(const std::string& name)
{
    static const char* const kKnown[] = {
        QT_TRANSLATE_NOOP("RuleName", "Threshold"),
        QT_TRANSLATE_NOOP("RuleName", "Frequency"),
        QT_TRANSLATE_NOOP("RuleName", "Frequency (naive)"),
        QT_TRANSLATE_NOOP("RuleName", "Deviation"),
        QT_TRANSLATE_NOOP("RuleName", "Cycle"),
        QT_TRANSLATE_NOOP("RuleName", "Unusual large amount"),
        QT_TRANSLATE_NOOP("RuleName", "All rules combined"),
    };
    for (const char* known : kKnown)
        if (name == known)
            return QCoreApplication::translate("RuleName", known);
    return fromStd(name);
}

namespace {

[[maybe_unused]] const char* const kWords[] = {
    QT_TRANSLATE_NOOP("AccountKind", "personal"),
    QT_TRANSLATE_NOOP("AccountKind", "business"),
    QT_TRANSLATE_NOOP("AccountKind", "merchant"),
    QT_TRANSLATE_NOOP("ReasonType", "payment"),
    QT_TRANSLATE_NOOP("ReasonType", "transfer"),
    QT_TRANSLATE_NOOP("ReasonType", "withdrawal"),
    QT_TRANSLATE_NOOP("ReasonType", "deposit"),
    QT_TRANSLATE_NOOP("ReasonType", "transaction"),
};

QString word(const char* context, const std::string& text)
{
    return QCoreApplication::translate(context, text.c_str());
}

QString joinParts(const std::vector<argus::Finding>& parts)
{
    QStringList texts;
    for (const argus::Finding& part : parts)
        texts << ruleTitle(part.ruleName) + ": " + reasonText(part);
    return texts.join("; ");
}

} // namespace

QString reasonText(const argus::Finding& finding)
{
    const auto& a = finding.args;
    const auto arg = [&a](std::size_t i) { return i < a.size() ? fromStd(a[i]) : QString(); };
    switch (finding.code) {
    case argus::ReasonCode::Threshold:
        return QCoreApplication::translate("Reason", "amount %1 exceeds the limit %2 for a %3 account")
            .arg(arg(0), arg(1), a.size() > 2 ? word("AccountKind", a[2]) : QString());
    case argus::ReasonCode::Frequency:
        return QCoreApplication::translate("Reason", "%1 transactions in %2 s, allowed at most %3").arg(arg(0), arg(1), arg(2));
    case argus::ReasonCode::Deviation:
        return QCoreApplication::translate("Reason", "amount %1 is %2 standard deviations above the usual %3 for a %4 (allowed up to %5)")
            .arg(arg(0), arg(1), arg(2), a.size() > 3 ? word("ReasonType", a[3]) : QString(), arg(4));
    case argus::ReasonCode::Cycle: return QCoreApplication::translate("Reason", "money went around the cycle %1 in %2 min").arg(arg(0), arg(1));
    case argus::ReasonCode::AllOf:
    case argus::ReasonCode::AnyOf: return joinParts(finding.parts);
    case argus::ReasonCode::Weighted:
        return QCoreApplication::translate("Reason", "weighted score %1 (threshold %2): %3").arg(arg(0), arg(1), joinParts(finding.parts));
    case argus::ReasonCode::Custom: break;
    }
    return fromStd(finding.reason);
}

QString fromStd(const std::string& text)
{
    return QString::fromStdString(text);
}
