---
tags: [argus, uml]
created: 2026-11-09
---

# UML 4 — генератор даних

Пов'язані нотатки: [[UML — огляд]], [[UML 3 — аналіз і результати]].

```mermaid
classDiagram
    class GeneratorSettings {
        <<struct>>
        +unsigned seed
        +int people
        +int businesses
        +int merchants
        +int days
    }
    class DataGenerator {
        -GeneratorSettings settings_
        -vector~ScenarioEntry~ scenarios_
        +DataGenerator(settings)
        +addScenario(scenario, occurrences)
        +generate() GeneratedData
        -createAccounts(context)
        -generatePersonDay(context, person, typicalPurchase, dayStart)
        -generateBusinessDay(context, business, dayStart)
    }
    class GeneratorContext {
        -mt19937 random_
        -vector~Account~ accounts_
        -map~AccountKind, vector~AccountId~~ pickable_
        -vector~DraftTransaction~ drafts_
        +randomInt(min, max) int
        +randomCents(min, max) Cents
        +randomTime(from, to) Timestamp
        +chance(oneIn) bool
        +addAccount(prefix, owner, kind) AccountId
        +addScenarioAccount(prefix, owner, kind) AccountId
        +pick(kind, except) AccountId
        +addTransaction(draft)
        +build() GeneratedData
    }
    class DraftTransaction {
        <<struct>>
        +Timestamp time
        +AccountId from
        +AccountId to
        +Cents amount
        +TransactionType type
        +string scenario
    }
    class GeneratedData {
        <<struct>>
        +TransactionSet data
        +Labels labels
    }

    class FraudScenario {
        <<abstract>>
        -string name_
        +name() string
        +inject(context)*
        #addFraud(context, time, from, to, amount, type)
    }
    class CardTestingScenario {
        +inject(context)
    }
    class AccountTakeoverScenario {
        +inject(context)
    }
    class MoneyMuleScenario {
        +inject(context)
    }
    class CycleLaunderingScenario {
        +inject(context)
    }

    FraudScenario <|-- CardTestingScenario
    FraudScenario <|-- AccountTakeoverScenario
    FraudScenario <|-- MoneyMuleScenario
    FraudScenario <|-- CycleLaunderingScenario
    DataGenerator *-- GeneratorSettings
    DataGenerator *-- "0..*" FraudScenario : володіє
    DataGenerator ..> GeneratorContext : створює на час generate
    FraudScenario ..> GeneratorContext : додає транзакції
    GeneratorContext *-- "0..*" DraftTransaction
    GeneratorContext ..> GeneratedData : build
```

**Що тут важливо:**
- **Ще одна ієрархія з поліморфізмом**: `DataGenerator` викликає `inject` кожного сценарію, не знаючи, який це
  сценарій. Новий сценарій — новий нащадок `FraudScenario` і один рядок у `makeDefaultGenerator`.
- `addFraud` — `protected`-помічник базового класу: він сам ставить мітку сценарію, тож нащадок не може забути
  позначити свою транзакцію шахрайською.
- `GeneratorContext` — спільний «робочий стіл» для генератора і сценаріїв: випадкові числа з фіксованим зерном,
  рахунки, чернетки транзакцій. `build()` упорядковує чернетки за часом і складає `TransactionSet` і `Labels`.
