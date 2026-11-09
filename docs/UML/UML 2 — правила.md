---
tags: [argus, uml]
created: 2026-11-09
---

# UML 2 — правила

Пов'язані нотатки: [[UML — огляд]], [[UML 1 — модель даних]], [[UML 3 — аналіз і результати]].

```mermaid
classDiagram
    class Rule {
        <<abstract>>
        -string name_
        +Rule(name)
        +name() string
        +inspect(tx, history) optional~Finding~*
        +reset()
        #makeFinding(tx, score, reason) Finding
    }

    class ThresholdRule {
        -ThresholdLimits limits_
        +inspect(tx, history) optional~Finding~
        -limitFor(kind) Cents
    }
    class FrequencyRule {
        -FrequencyLimits limits_
        -unordered_map~AccountId, deque~Timestamp~~ windows_
        +inspect(tx, history) optional~Finding~
        +reset()
    }
    class NaiveFrequencyRule {
        -FrequencyLimits limits_
        +inspect(tx, history) optional~Finding~
    }
    class DeviationRule {
        -DeviationLimits limits_
        -unordered_map~AccountId, RunningStats~ stats_
        +inspect(tx, history) optional~Finding~
        +reset()
    }
    class RunningStats {
        -size_t count_
        -double mean_
        -double m2_
        +add(value)
        +mean() double
        +standardDeviation() double
    }
    class CycleRule {
        -CycleLimits limits_
        +inspect(tx, history) optional~Finding~
        -search(history, path, target, notBefore, firstTime) bool
    }

    class CompositeRule {
        <<abstract>>
        -vector~Child~ children_
        +add(child, weight)
        +childCount() size_t
        +inspect(tx, history) optional~Finding~
        +reset()
        #combine(tx, results) optional~Finding~*
        #joinReasons(results)$ string
    }
    class AllOfRule {
        #combine(tx, results) optional~Finding~
    }
    class AnyOfRule {
        #combine(tx, results) optional~Finding~
    }
    class WeightedRule {
        -double threshold_
        #combine(tx, results) optional~Finding~
    }

    class Finding {
        <<struct>>
        +string transactionId
        +string ruleName
        +double score
        +string reason
    }
    class TransactionHistory {
        <<interface>>
    }

    Rule <|-- ThresholdRule
    Rule <|-- FrequencyRule
    Rule <|-- NaiveFrequencyRule
    Rule <|-- DeviationRule
    Rule <|-- CycleRule
    Rule <|-- CompositeRule
    CompositeRule <|-- AllOfRule
    CompositeRule <|-- AnyOfRule
    CompositeRule <|-- WeightedRule
    CompositeRule *-- "1..*" Rule : діти
    DeviationRule *-- RunningStats : вкладений клас
    Rule ..> Finding : створює
    Rule ..> TransactionHistory : читає
```

**Що тут важливо:**
- **Абстрактний клас** `Rule`: поле назви, готові методи `name()` і `makeFinding()`, чисто віртуальний `inspect`.
  Заборонене копіювання (захист від зрізання).
- **Поліморфізм і Strategy**: аналізатор викликає `inspect`, не знаючи, яке саме правило перед ним.
- **Два способи однієї задачі**: `FrequencyRule` (ковзне вікно, O(1) амортизовано) і `NaiveFrequencyRule`
  (перегляд історії, O(k)). Спільне в них — вільні функції, а не спільний батьківський клас.
- **Composite**: `CompositeRule` саме є `Rule` і **володіє** дітьми-правилами (зафарбований ромб на зв'язку
  `CompositeRule *-- Rule`). Діти теж можуть бути складеними — виходить дерево.
- **Template Method**: `CompositeRule::inspect` (`final`) питає всіх дітей і викликає абстрактний `combine`,
  який по-своєму реалізують `AllOfRule`, `AnyOfRule`, `WeightedRule`.
- `RunningStats` — **вкладений** приватний клас `DeviationRule` (алгоритм Велфорда).

Параметри правил — прості структури `ThresholdLimits`, `FrequencyLimits`, `DeviationLimits`, `CycleLimits`
(не показані, щоб не перевантажувати діаграму).
