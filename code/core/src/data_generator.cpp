#include "argus/data_generator.h"

#include <cmath>
#include <string>
#include <utility>

#include "argus/errors.h"

namespace argus {

namespace {

// 2026-03-01 00:00:00 UTC — початок згенерованого періоду.
constexpr Timestamp kPeriodStart = 1'772'323'200;
constexpr Timestamp kDay = 86'400;
constexpr Timestamp kHour = 3'600;

constexpr Cents hryvnias(Cents amount)
{
    return amount * 100;
}

} // namespace

DataGenerator::DataGenerator(GeneratorSettings settings)
    : settings_(settings)
{
    if (settings_.people < 2 || settings_.businesses < 1 || settings_.merchants < 1 || settings_.days < 1)
        throw ValidationError("генератору потрібні щонайменше 2 людини, 1 бізнес, 1 продавець і 1 день");
}

void DataGenerator::addScenario(std::unique_ptr<FraudScenario> scenario, int occurrences)
{
    if (!scenario || occurrences < 1)
        throw ValidationError("сценарій має бути заданий і вбудовуватися хоча б раз");
    scenarios_.push_back({std::move(scenario), occurrences});
}

GeneratedData DataGenerator::generate() const
{
    GeneratorContext context(settings_.seed, kPeriodStart, kPeriodStart + settings_.days * kDay);
    createAccounts(context);

    // У кожного клієнта своя типова покупка: від кави до великого кошика продуктів.
    std::vector<Cents> typicalPurchase;
    for (std::size_t i = 0; i < context.accountsOf(AccountKind::Personal).size(); ++i)
        typicalPurchase.push_back(context.randomCents(hryvnias(50), hryvnias(400)));

    const std::vector<AccountId>& people = context.accountsOf(AccountKind::Personal);
    const std::vector<AccountId>& businesses = context.accountsOf(AccountKind::Business);
    for (int day = 0; day < settings_.days; ++day) {
        const Timestamp dayStart = kPeriodStart + day * kDay;
        for (std::size_t i = 0; i < people.size(); ++i)
            generatePersonDay(context, people[i], typicalPurchase[i], dayStart);
        for (const AccountId& business : businesses)
            generateBusinessDay(context, business, dayStart);
    }

    // Шахрайство вбудовується поверх звичайного життя. Поліморфний виклик: inject того
    // сценарію, яким об'єкт є насправді.
    for (const ScenarioEntry& entry : scenarios_) {
        for (int i = 0; i < entry.occurrences; ++i)
            entry.scenario->inject(context);
    }
    return context.build();
}

void DataGenerator::createAccounts(GeneratorContext& context) const
{
    for (int i = 1; i <= settings_.people; ++i)
        context.addAccount("P", "Клієнт " + std::to_string(i), AccountKind::Personal);
    for (int i = 1; i <= settings_.businesses; ++i)
        context.addAccount("B", "ТОВ «Компанія " + std::to_string(i) + "»", AccountKind::Business);
    for (int i = 1; i <= settings_.merchants; ++i)
        context.addAccount("S", "Магазин " + std::to_string(i), AccountKind::Merchant);
}

void DataGenerator::generatePersonDay(GeneratorContext& context, const AccountId& person, Cents typicalPurchase,
    Timestamp dayStart) const
{
    const Timestamp morning = dayStart + 8 * kHour;
    const Timestamp evening = dayStart + 22 * kHour;

    // Зарплата першого дня — щоб на рахунку «були гроші». Правила поповнення не перевіряють.
    if (dayStart == context.start())
        context.addTransaction({dayStart + 9 * kHour, "", person, context.randomCents(hryvnias(15'000), hryvnias(40'000)),
            TransactionType::Deposit, ""});

    // 0–3 покупки на день, кожна в межах 50–160 % від типової.
    const int purchases = context.randomInt(0, 3);
    for (int i = 0; i < purchases; ++i) {
        const auto amount = static_cast<Cents>(std::llround(static_cast<double>(typicalPurchase) * context.randomReal(0.5, 1.6)));
        context.addTransaction({context.randomTime(morning, evening), person, context.pick(AccountKind::Merchant),
            amount, TransactionType::Payment, ""});
    }

    // Зрідка — переказ знайомому і зняття готівки.
    if (context.chance(10))
        context.addTransaction({context.randomTime(morning, evening), person, context.pick(AccountKind::Personal, person),
            context.randomCents(hryvnias(100), hryvnias(1'500)), TransactionType::Transfer, ""});
    if (context.chance(12))
        context.addTransaction({context.randomTime(morning, evening), person, "",
            context.randomCents(hryvnias(200), hryvnias(2'000)), TransactionType::Withdrawal, ""});
}

void DataGenerator::generateBusinessDay(GeneratorContext& context, const AccountId& business, Timestamp dayStart) const
{
    // Компанія закуповується у продавців 1–3 рази на день на великі суми.
    const int purchases = context.randomInt(1, 3);
    for (int i = 0; i < purchases; ++i)
        context.addTransaction({context.randomTime(dayStart + 9 * kHour, dayStart + 18 * kHour), business,
            context.pick(AccountKind::Merchant), context.randomCents(hryvnias(3'000), hryvnias(30'000)),
            TransactionType::Payment, ""});
}

} // namespace argus
