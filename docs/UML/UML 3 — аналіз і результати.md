---
tags: [argus, uml]
created: 2026-11-09
---

# UML 3 — аналіз і результати

Пов'язані нотатки: [[UML — огляд]], [[UML 2 — правила]], [[UML 7 — послідовності]].

```mermaid
classDiagram
    class Analyzer {
        -vector~unique_ptr~Rule~~ rules_
        -vector~AnalysisObserver*~ observers_
        -unique_ptr~TransactionSet~ seen_
        -Report report_
        +addRule(rule)
        +subscribe(observer)
        +unsubscribe(observer)
        +run(data) Report
        +start(data)
        +feed(tx) vector~Finding~
        +isStarted() bool
        +liveReport() Report
    }
    class AnalysisObserver {
        <<interface>>
        +onTransactionAnalyzed(tx, findings)*
    }
    class Rule {
        <<abstract>>
    }
    class TransactionSet

    class Report {
        -vector~string~ ruleNames_
        -vector~Finding~ findings_
        -unordered_map~string, size_t~ countByRule_
        -unordered_map~string, vector~size_t~~ byTransaction_
        -size_t analyzedCount_
        +add(finding)
        +countFor(ruleName) size_t
        +findingsFor(transactionId) vector~Finding*~
        +isSuspicious(transactionId) bool
        +suspiciousCount() size_t
    }

    class RuleSettings {
        <<struct>>
        +bool thresholdEnabled
        +ThresholdLimits threshold
        +bool frequencyEnabled
        +FrequencyLimits frequency
        +bool deviationEnabled
        +DeviationLimits deviation
        +bool cycleEnabled
        +CycleLimits cycle
        +bool combinedEnabled
        +Cents combinedMinAmount
    }
    class RuleFactory {
        +create(settings) Analyzer
    }

    class Labels {
        -unordered_map~string, string~ scenarioById_
        +add(transactionId, scenario)
        +isFraud(transactionId) bool
        +scenarioOf(transactionId) string
        +count() size_t
    }
    class Evaluator {
        +kAllRules$ string
        +evaluate(report, labels) vector~RuleQuality~
        +coverage(report, labels) vector~ScenarioCoverage~
    }
    class RuleQuality {
        <<struct>>
        +string ruleName
        +size_t truePositives
        +size_t falsePositives
        +size_t falseNegatives
        +precision() double
        +recall() double
        +f1() double
    }

    class FrequencyBenchmark {
        -FrequencyLimits limits_
        -size_t accounts_
        -unsigned seed_
        +measure(transactions) BenchmarkPoint
        +makeData(transactions) TransactionSet
    }

    Analyzer *-- "0..*" Rule : володіє
    Analyzer --> "0..*" AnalysisObserver : повідомляє
    Analyzer *-- TransactionSet : seen — минуле
    Analyzer *-- Report : живий звіт
    Analyzer ..> TransactionSet : аналізує
    RuleFactory ..> RuleSettings : читає
    RuleFactory ..> Analyzer : створює
    Evaluator ..> Report : читає
    Evaluator ..> Labels : читає
    Evaluator ..> RuleQuality : створює
    FrequencyBenchmark ..> Analyzer : міряє
```

**Що тут важливо:**
- **Композиція й асоціація поруч**: `Analyzer` **володіє** правилами (`unique_ptr`, зафарбований ромб) і
  **не володіє** спостерігачами (сирі вказівники, суцільна лінія зі стрілкою). Агрегацією (порожній ромб) це не є:
  спостерігач не є частиною аналізатора, а агрегація — це саме «частина — ціле» (методичка до лаб. 7). Різницю часто питають.
- **Observer**: `AnalysisObserver` — інтерфейс; аналізатор повідомляє всіх підписаних про кожну транзакцію.
  Реалізує його вкладка живого режиму ([[UML 6 — застосунок Qt]]).
- **Factory**: `RuleFactory` створює `Analyzer` з потрібними правилами за `RuleSettings`; хто користується
  аналізатором, не знає конкретних класів правил.
- **Інверсія залежностей**: `Analyzer` знає лише абстрактний `Rule` і інтерфейс `AnalysisObserver`.
- `Labels` (правильні відповіді) бачить лише `Evaluator`, правила й аналізатор — ні.
