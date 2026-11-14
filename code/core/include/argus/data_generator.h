#pragma once

#include <memory>
#include <vector>

#include "argus/fraud_scenario.h"

namespace argus {

struct GeneratorSettings {
    unsigned seed = 42;
    int people = 40;
    int businesses = 4;
    int merchants = 12;
    int days = 14;
};

class DataGenerator {
public:
    explicit DataGenerator(GeneratorSettings settings);

    void addScenario(std::unique_ptr<FraudScenario> scenario, int occurrences);

    GeneratedData generate() const;

    const GeneratorSettings& settings() const noexcept { return settings_; }

private:
    void createAccounts(GeneratorContext& context) const;
    void generatePersonDay(GeneratorContext& context, const AccountId& person, Cents typicalPurchase,
        Timestamp dayStart) const;
    void generateBusinessDay(GeneratorContext& context, const AccountId& business, Timestamp dayStart) const;

    struct ScenarioEntry {
        std::unique_ptr<FraudScenario> scenario;
        int occurrences;
    };

    GeneratorSettings settings_;
    std::vector<ScenarioEntry> scenarios_;
};

} // namespace argus
