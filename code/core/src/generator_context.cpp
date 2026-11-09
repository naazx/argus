#include "argus/generator_context.h"

#include <algorithm>
#include <cstdio>
#include <utility>

#include "argus/errors.h"

namespace argus {

GeneratorContext::GeneratorContext(unsigned seed, Timestamp start, Timestamp end)
    : random_(seed)
    , start_(start)
    , end_(end)
{
    if (end_ <= start_)
        throw ValidationError("кінець періоду генерації має бути пізніше за початок");
}

// uniform_*_distribution перетворює «сирі» числа генератора на рівномірні в потрібних межах.
int GeneratorContext::randomInt(int min, int max)
{
    return std::uniform_int_distribution<int>(min, max)(random_);
}

Cents GeneratorContext::randomCents(Cents min, Cents max)
{
    return std::uniform_int_distribution<Cents>(min, max)(random_);
}

double GeneratorContext::randomReal(double min, double max)
{
    return std::uniform_real_distribution<double>(min, max)(random_);
}

Timestamp GeneratorContext::randomTime(Timestamp from, Timestamp to)
{
    return std::uniform_int_distribution<Timestamp>(from, to)(random_);
}

bool GeneratorContext::chance(int oneIn)
{
    return randomInt(1, oneIn) == 1;
}

AccountId GeneratorContext::addAccount(const std::string& prefix, const std::string& owner, AccountKind kind)
{
    AccountId id = createAccount(prefix, owner, kind);
    pickable_[kind].push_back(id);
    return id;
}

AccountId GeneratorContext::addScenarioAccount(const std::string& prefix, const std::string& owner, AccountKind kind)
{
    return createAccount(prefix, owner, kind);
}

AccountId GeneratorContext::createAccount(const std::string& prefix, const std::string& owner, AccountKind kind)
{
    char number[16];
    std::snprintf(number, sizeof number, "%03d", ++nextNumber_[prefix]);
    AccountId id = prefix + number;
    accounts_.emplace_back(id, owner, kind);
    return id;
}

AccountId GeneratorContext::pick(AccountKind kind, const AccountId& except)
{
    const std::vector<AccountId>& candidates = accountsOf(kind);
    const bool onlyExcept = candidates.size() == 1 && candidates.front() == except;
    if (candidates.empty() || onlyExcept)
        throw ValidationError("немає рахунку типу " + formatAccountKind(kind) + " для вибору");

    while (true) {
        const AccountId& id = candidates[static_cast<std::size_t>(randomInt(0, static_cast<int>(candidates.size()) - 1))];
        if (id != except)
            return id;
    }
}

const std::vector<AccountId>& GeneratorContext::accountsOf(AccountKind kind) const
{
    static const std::vector<AccountId> kEmpty;
    const auto it = pickable_.find(kind);
    return it == pickable_.end() ? kEmpty : it->second;
}

void GeneratorContext::addTransaction(DraftTransaction draft)
{
    drafts_.push_back(std::move(draft));
}

GeneratedData GeneratorContext::build() const
{
    std::vector<DraftTransaction> drafts = drafts_;
    std::stable_sort(drafts.begin(), drafts.end(),
        [](const DraftTransaction& a, const DraftTransaction& b) { return a.time < b.time; });

    GeneratedData result;
    for (const Account& account : accounts_)
        result.data.addAccount(account);

    for (std::size_t i = 0; i < drafts.size(); ++i) {
        char id[16];
        std::snprintf(id, sizeof id, "G%06zu", i + 1);
        const DraftTransaction& draft = drafts[i];
        result.data.add(Transaction(id, draft.time, draft.from, draft.to, draft.amount, draft.type));
        if (!draft.scenario.empty())
            result.labels.add(id, draft.scenario);
    }
    return result;
}

} // namespace argus
