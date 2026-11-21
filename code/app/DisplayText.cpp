#include "DisplayText.h"

#include <QCoreApplication>
#include <QRegularExpression>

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

QString translateReason(const QString& reason)
{
    static const QRegularExpression weighted(R"(^weighted score (\S+) \(threshold (\S+)\): (.*)$)");
    if (const auto m = weighted.match(reason); m.hasMatch())
        return QCoreApplication::translate("Reason", "weighted score %1 (threshold %2): %3")
            .arg(m.captured(1), m.captured(2), translateReason(m.captured(3)));

    // a composite rule joins its children as "Name: reason; Name: reason"
    if (reason.contains("; ") || reason.indexOf(": ") > 0) {
        QStringList parts;
        for (const QString& part : reason.split("; ")) {
            const qsizetype colon = part.indexOf(": ");
            if (colon <= 0)
                return reason;
            parts << ruleTitle(part.left(colon).toStdString()) + ": " + translateReason(part.mid(colon + 2));
        }
        return parts.join("; ");
    }

    static const QRegularExpression threshold(R"(^amount (\S+) exceeds the limit (\S+) for a (\w+) account$)");
    if (const auto m = threshold.match(reason); m.hasMatch())
        return QCoreApplication::translate("Reason", "amount %1 exceeds the limit %2 for a %3 account")
            .arg(m.captured(1), m.captured(2), QCoreApplication::translate("AccountKind", m.captured(3).toUtf8().constData()));

    static const QRegularExpression frequency(R"(^(\d+) transactions in (\d+) s, allowed at most (\d+)$)");
    if (const auto m = frequency.match(reason); m.hasMatch())
        return QCoreApplication::translate("Reason", "%1 transactions in %2 s, allowed at most %3").arg(m.captured(1), m.captured(2), m.captured(3));

    static const QRegularExpression deviation(
        R"(^amount (\S+) is (\S+) standard deviations above the usual (\S+) \(allowed up to (\S+)\)$)");
    if (const auto m = deviation.match(reason); m.hasMatch())
        return QCoreApplication::translate("Reason", "amount %1 is %2 standard deviations above the usual %3 (allowed up to %4)")
            .arg(m.captured(1), m.captured(2), m.captured(3), m.captured(4));

    static const QRegularExpression cycle(R"(^money went around the cycle (.+) in (\d+) min$)");
    if (const auto m = cycle.match(reason); m.hasMatch())
        return QCoreApplication::translate("Reason", "money went around the cycle %1 in %2 min").arg(m.captured(1), m.captured(2));

    return reason;
}

[[maybe_unused]] const char* const kAccountKinds[] = {
    QT_TRANSLATE_NOOP("AccountKind", "personal"),
    QT_TRANSLATE_NOOP("AccountKind", "business"),
    QT_TRANSLATE_NOOP("AccountKind", "merchant"),
};

} // namespace

QString reasonText(const std::string& reason)
{
    return translateReason(fromStd(reason));
}

QString fromStd(const std::string& text)
{
    return QString::fromStdString(text);
}
