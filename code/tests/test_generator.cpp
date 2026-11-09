#include <doctest/doctest.h>

#include <memory>
#include <string>

#include "argus/data_generator.h"
#include "argus/errors.h"

using namespace argus;

namespace {

GeneratorSettings smallSettings(unsigned seed = 7)
{
    GeneratorSettings settings;
    settings.seed = seed;
    settings.people = 5;
    settings.businesses = 1;
    settings.merchants = 3;
    settings.days = 3;
    return settings;
}

// Найпростіший сценарій для тестів: один переказ на новий рахунок.
class OneTransferScenario final : public FraudScenario {
public:
    OneTransferScenario()
        : FraudScenario("one_transfer")
    {
    }

    void inject(GeneratorContext& context) const override
    {
        const AccountId thief = context.addScenarioAccount("X", "Шахрай", AccountKind::Personal);
        addFraud(context, context.end() - 10, context.pick(AccountKind::Personal), thief, 500'00,
            TransactionType::Transfer);
    }
};

} // namespace

TEST_CASE("GeneratorContext: рахунки і вибір")
{
    GeneratorContext context(1, 0, 100);
    const AccountId p1 = context.addAccount("P", "А", AccountKind::Personal);
    const AccountId p2 = context.addAccount("P", "Б", AccountKind::Personal);
    const AccountId x1 = context.addScenarioAccount("X", "В", AccountKind::Personal);

    CHECK(p1 == "P001");
    CHECK(p2 == "P002");
    CHECK(x1 == "X001");
    CHECK(context.accountsOf(AccountKind::Personal).size() == 2); // рахунок сценарію не вибирається

    for (int i = 0; i < 20; ++i)
        CHECK(context.pick(AccountKind::Personal, p1) == p2);
    CHECK_THROWS_AS(context.pick(AccountKind::Merchant), ValidationError);
    CHECK_THROWS_AS(GeneratorContext(1, 100, 100), ValidationError);
}

TEST_CASE("GeneratorContext: build упорядковує за часом і ставить мітки")
{
    GeneratorContext context(1, 0, 100);
    const AccountId a = context.addAccount("P", "А", AccountKind::Personal);
    const AccountId b = context.addAccount("P", "Б", AccountKind::Personal);
    context.addTransaction({50, a, b, 100, TransactionType::Transfer, "fraud"});
    context.addTransaction({10, b, a, 200, TransactionType::Transfer, ""});

    const GeneratedData result = context.build();
    REQUIRE(result.data.transactionCount() == 2);
    CHECK(result.data.transactions()[0].id() == "G000001");
    CHECK(result.data.transactions()[0].timestamp() == 10);
    CHECK(result.labels.count() == 1);
    CHECK(result.labels.scenarioOf("G000002") == "fraud");
}

TEST_CASE("DataGenerator: те саме зерно — ті самі дані")
{
    const GeneratedData first = DataGenerator(smallSettings(7)).generate();
    const GeneratedData second = DataGenerator(smallSettings(7)).generate();
    const GeneratedData other = DataGenerator(smallSettings(8)).generate();

    REQUIRE(first.data.transactionCount() == second.data.transactionCount());
    for (std::size_t i = 0; i < first.data.transactionCount(); ++i) {
        CHECK(first.data.transactions()[i].timestamp() == second.data.transactions()[i].timestamp());
        CHECK(first.data.transactions()[i].amount() == second.data.transactions()[i].amount());
    }

    bool differs = first.data.transactionCount() != other.data.transactionCount();
    for (std::size_t i = 0; !differs && i < first.data.transactionCount(); ++i)
        differs = first.data.transactions()[i].amount() != other.data.transactions()[i].amount();
    CHECK(differs);
}

TEST_CASE("DataGenerator: звичайні дані без шахрайства")
{
    const GeneratedData result = DataGenerator(smallSettings()).generate();

    CHECK(result.data.accounts().size() == 5 + 1 + 3);
    CHECK(result.data.transactionCount() > 15); // щонайменше зарплати й покупки бізнесу
    CHECK(result.labels.empty());
    // Продавці лише отримують гроші.
    CHECK(result.data.outgoing("S001").empty());
}

TEST_CASE("DataGenerator: сценарії вбудовуються з мітками")
{
    DataGenerator generator(smallSettings());
    generator.addScenario(std::make_unique<OneTransferScenario>(), 3);
    const GeneratedData result = generator.generate();

    CHECK(result.labels.count() == 3);
    CHECK(result.data.findAccount("X003") != nullptr);
    for (const auto& label : result.labels.all())
        CHECK(label.second == "one_transfer");
}

TEST_CASE("DataGenerator: некоректні налаштування")
{
    GeneratorSettings settings = smallSettings();
    settings.people = 1;
    CHECK_THROWS_AS(DataGenerator{settings}, ValidationError);

    DataGenerator generator(smallSettings());
    CHECK_THROWS_AS(generator.addScenario(nullptr, 1), ValidationError);
    CHECK_THROWS_AS(generator.addScenario(std::make_unique<OneTransferScenario>(), 0), ValidationError);
}
