#pragma once

#include <string>

#include "argus/types.h"

namespace argus {

enum class AccountKind { Personal, Business, Merchant };

std::string formatAccountKind(AccountKind kind);

AccountKind parseAccountKind(const std::string& text);

class Account {
public:
    Account(AccountId id, std::string owner, AccountKind kind);

    const AccountId& id() const noexcept { return id_; }
    const std::string& owner() const noexcept { return owner_; }
    AccountKind kind() const noexcept { return kind_; }

private:
    AccountId id_;
    std::string owner_;
    AccountKind kind_;
};

} // namespace argus
