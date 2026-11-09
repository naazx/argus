#pragma once

#include <memory>
#include <vector>

#include "argus/fraud_scenario.h"

namespace argus {

// Скільки і чого генерувати. Однакові налаштування й зерно дають однакові дані.
struct GeneratorSettings {
    unsigned seed = 42;
    int people = 40;     // фізичні особи: P001…
    int businesses = 4;  // компанії: B001…
    int merchants = 12;  // продавці: S001…
    int days = 14;       // з 2026-03-01
};

// Генератор тестових даних: створює рахунки і «звичайне життя» (покупки, перекази, зарплати),
// а потім вбудовує в нього сценарії шахрайства з відомою відповіддю.
//
// Звичайні клієнти мають свою типову суму покупки, тож поведінка кожного стабільна,
// як у справжніх людей. Саме тому правило відхилення може помітити незвичне.
class DataGenerator {
public:
    // Кидає ValidationError, якщо людей менше 2 або бізнесів, продавців чи днів менше 1.
    explicit DataGenerator(GeneratorSettings settings);

    // Сценарій вбудовуватиметься occurrences разів. Кидає ValidationError для nullptr або occurrences < 1.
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
