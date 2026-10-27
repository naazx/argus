#include "argus/account.h"

#include <utility>

#include "argus/errors.h"

namespace argus {

std::string formatAccountKind(AccountKind kind)
{
    switch (kind) {
    case AccountKind::Personal: return "personal";
    case AccountKind::Business: return "business";
    case AccountKind::Merchant: return "merchant";
    }
    return "unknown";
}

AccountKind parseAccountKind(const std::string& text)
{
    if (text == "personal")
        return AccountKind::Personal;
    if (text == "business")
        return AccountKind::Business;
    if (text == "merchant")
        return AccountKind::Merchant;
    throw ValidationError("невідомий тип рахунку «" + text + "» (очікується personal, business або merchant)");
}

Account::Account(AccountId id, std::string owner, AccountKind kind)
    : id_(std::move(id))
    , owner_(std::move(owner))
    , kind_(kind)
{
    if (id_.empty())
        throw ValidationError("порожній ідентифікатор рахунку");
    if (owner_.empty())
        throw ValidationError("рахунок " + id_ + ": не вказано власника");
}

} // namespace argus
