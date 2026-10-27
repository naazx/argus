# Argus — проєкт системи

Курсовий проєкт з ООП, варіант 7: «Аналіз транзакцій та виявлення нетипових операцій».
Стек: C++17, Qt 6 (Widgets + Charts), CMake.

## 1. Ідея

Система отримує потік фінансових транзакцій і шукає підозрілі операції за набором
правил. Щоб перевіряти якість правил, окремий генератор створює реалістичні дані:
звичайних клієнтів зі своїми звичками і **вбудовані сценарії шахрайства**, де ми
наперед знаємо правильну відповідь. Тоді можна рахувати, скільки шахрайств знайшло
кожне правило і скільки разів воно помилилось.

## 2. Ключові проєктні рішення

| Рішення | Чому |
|---|---|
| `core` не залежить від Qt | логіку можна тестувати окремо і замінити UI без змін у моделі |
| Гроші зберігаються як `int64_t` у копійках | `double` дає похибки округлення (0.1 + 0.2 ≠ 0.3), для грошей це неприпустимо |
| Час зберігається як `int64_t` Unix-секунди | просте порівняння й віднімання; формат `YYYY-MM-DD HH:MM:SS` парситься на вході |
| Правила **інкрементні**: отримують транзакції по одній у порядку часу | один і той самий код працює і для пакетного аналізу файлу, і для «живого» режиму |
| Правило бачить лише **минуле** (`TransactionHistory`) | як у реальній системі: на момент операції майбутнього ще немає; немає «підглядання у відповідь» |
| Мітки шахрайства лежать в окремому файлі `labels.csv` | детектор не повинен бачити правильних відповідей; їх використовує тільки `Evaluator` |
| Транзакція незмінна після створення і перевіряється в конструкторі | некоректний об'єкт не може з'явитися в системі |

## 3. Класи

### Модель даних

**`Transaction`** — одна операція (незмінна).
- поля: `id`, `timestamp`, `from`, `to` (id рахунків), `amountCents`, `type`
  (`Payment`, `Transfer`, `Withdrawal`, `Deposit`)
- конструктор кидає `ValidationError`, якщо сума ≤ 0, порожній id або переказ на той самий рахунок

**`Account`** — рахунок.
- поля: `id`, `owner`, `kind` (`Personal`, `Business`, `Merchant`)
- `kind` потрібен, бо норми для бізнесу й фізособи різні (див. `ThresholdRule`)

**`TransactionHistory`** — інтерфейс «тільки для читання» до минулих транзакцій.
- `outgoing(accountId)`, `incoming(accountId)` — транзакції рахунку в порядку часу
- `account(id)` — дані рахунку
- правила отримують тільки цей інтерфейс, тому **не можуть змінити дані**

**`TransactionSet`** — реалізує `TransactionHistory`, володіє даними.
- `std::vector<Transaction>` — усі транзакції, відсортовані за часом
- `std::unordered_map<AccountId, std::vector<size_t>>` — індекси вихідних і вхідних
  транзакцій кожного рахунку: пошук історії рахунку за O(1) замість перегляду всього списку
- `std::unordered_map<AccountId, Account>` — рахунки

### Правила (поліморфізм, патерн Strategy)

**`Rule`** — абстрактний клас, спільний інтерфейс усіх правил:
```cpp
class Rule {
public:
    virtual ~Rule() = default;
    virtual std::string name() const = 0;
    virtual void reset() = 0;   // скинути внутрішній стан перед новим аналізом
    // Викликається для кожної транзакції в порядку часу.
    // history містить усі транзакції ДО поточної.
    virtual std::optional<Finding> inspect(const Transaction& tx,
                                           const TransactionHistory& history) = 0;
};
```

**`Finding`** — результат спрацювання: `transactionId`, `ruleName`, `score` (0…1),
`reason` (текст для людини, напр. «7 операцій за 60 с, норма ≤ 5»).

| Правило | Що шукає | Алгоритм | Складність |
|---|---|---|---|
| `ThresholdRule` | сума більша за ліміт для типу рахунку | порівняння | O(1) на транзакцію |
| `FrequencyRule` | забагато операцій з рахунку за вікно часу | ковзне вікно на `std::deque` для кожного рахунку | O(1) амортизовано |
| `NaiveFrequencyRule` | те саме | перегляд усієї історії рахунку | O(k), k — довжина історії рахунку → O(n²) сумарно |
| `DeviationRule` | сума сильно відхиляється від звичної для рахунку | z-оцінка; середнє й дисперсія оновлюються онлайн (алгоритм Велфорда) | O(1) |
| `CycleRule` | гроші пройшли по колу A → B → C → A за короткий час | DFS по графу переказів з обмеженням глибини і зростанням часу | O(b^d), b — переказів з рахунку у вікні, d — макс. довжина циклу |

Дві реалізації частотного правила дають однаковий результат (це перевіряє тест), але
різну швидкодію. Це і є вимога «два способи розв'язання + порівняння продуктивності».

### Комбінування правил (патерн Composite)

Комбінація правил сама є правилом, тому `Analyzer` не розрізняє простих і складених правил.

- **`AllOfRule`** (І): спрацьовує, коли спрацювали всі вкладені; `score = min`
- **`AnyOfRule`** (АБО): хоча б одне; `score = max`
- **`WeightedRule`**: зважена сума оцінок вкладених правил, спрацьовує, коли сума ≥ порогу

Приклад: «велика сума **І** (незвична для рахунку **АБО** після серії дрібних операцій)».

### Аналіз і результати

**`Analyzer`** — проганяє транзакції через набір правил.
- зберігає `std::vector<std::unique_ptr<Rule>>`, працює тільки з типом `Rule`
- `addRule(...)` — нові правила додаються **без зміни коду `Analyzer`**
- `run(const TransactionSet&) -> Report` — пакетний режим
- `feed(const Transaction&)` — живий режим, по одній транзакції
- сповіщає спостерігачів про кожне спрацювання (патерн **Observer**)

**`AnalysisObserver`** — інтерфейс спостерігача: `onFinding(const Finding&)`.
Його реалізують вікно Qt (алерт, підсвітка рядка) і консольний режим.

**`Report`** — усі `Finding` + статистика: кількість спрацювань кожного правила, сума
підозрілих операцій, час роботи кожного правила. Зберігається у CSV і JSON.

**`Evaluator`** — порівнює `Report` з `labels.csv`: precision, recall та F1 для кожного правила.
- *precision*: яка частка спрацювань справді шахрайство
- *recall*: яку частку шахрайств правило знайшло

### Робота з файлами і помилки

**`CsvReader`** — читає `transactions.csv`, `accounts.csv`, `labels.csv`.
- відсутній файл → `FileError`
- погані рядки не зупиняють завантаження: збираються в список `ParseError`
  (номер рядка + причина) і показуються користувачу
- порожній файл → коректний порожній набір і попередження

**`ReportWriter`** — зберігає звіт у CSV / JSON.

Ієрархія винятків: `ArgusError : std::runtime_error` → `FileError`, `ParseError`,
`ValidationError`.

### Генератор даних (окрема утиліта `fraudgen`)

**`DataGenerator`** — створює рахунки й «нормальні» транзакції за профілями
(`ClientProfile`: студент, сім'я, бізнес) і вбудовує в них сценарії.
Генератор випадкових чисел `std::mt19937` з фіксованим seed: результат відтворюваний.

**`FraudScenario`** — абстрактний клас сценарію шахрайства (ще одне місце поліморфізму):

| Сценарій | Що відбувається | Яке правило має зловити |
|---|---|---|
| `CardTestingScenario` | серія дрібних покупок за хвилину, потім одна велика | `FrequencyRule` |
| `AccountTakeoverScenario` | рахунок, що платив дрібно, раптом робить великий переказ на новий рахунок | `DeviationRule`, `ThresholdRule` |
| `MoneyMuleScenario` | гроші приходять і за годину розходяться на кілька рахунків | `FrequencyRule`, `DeviationRule` |
| `CycleLaunderingScenario` | перекази по колу між 3–5 рахунками | `CycleRule` |

## 4. Діаграма класів

```mermaid
classDiagram
    direction TB

    class Transaction {
        -string id
        -int64 timestamp
        -string from
        -string to
        -int64 amountCents
        -TransactionType type
        +Transaction(...)
        +id() string
        +amountCents() int64
    }
    class Account {
        -string id
        -string owner
        -AccountKind kind
    }
    class TransactionHistory {
        <<interface>>
        +outgoing(accountId) vector~Transaction*~
        +incoming(accountId) vector~Transaction*~
        +account(id) Account
    }
    class TransactionSet {
        -vector~Transaction~ transactions
        -unordered_map outgoingIndex
        -unordered_map incomingIndex
        -unordered_map accounts
        +add(Transaction)
        +addAccount(Account)
    }
    TransactionHistory <|.. TransactionSet
    TransactionSet *-- "0..*" Transaction
    TransactionSet *-- "0..*" Account

    class Rule {
        <<abstract>>
        +name() string
        +reset()
        +inspect(tx, history) optional~Finding~
    }
    class ThresholdRule
    class FrequencyRule {
        -unordered_map~string, deque~ windows
    }
    class NaiveFrequencyRule
    class DeviationRule {
        -unordered_map~string, RunningStats~ stats
    }
    class CycleRule
    class CompositeRule {
        <<abstract>>
        #vector~unique_ptr~Rule~~ children
        +add(unique_ptr~Rule~)
    }
    class AllOfRule
    class AnyOfRule
    class WeightedRule

    Rule <|-- ThresholdRule
    Rule <|-- FrequencyRule
    Rule <|-- NaiveFrequencyRule
    Rule <|-- DeviationRule
    Rule <|-- CycleRule
    Rule <|-- CompositeRule
    CompositeRule <|-- AllOfRule
    CompositeRule <|-- AnyOfRule
    CompositeRule <|-- WeightedRule
    CompositeRule o-- "1..*" Rule

    class Finding {
        +string transactionId
        +string ruleName
        +double score
        +string reason
    }
    class AnalysisObserver {
        <<interface>>
        +onFinding(Finding)
    }
    class Analyzer {
        -vector~unique_ptr~Rule~~ rules
        -vector~AnalysisObserver*~ observers
        +addRule(unique_ptr~Rule~)
        +subscribe(AnalysisObserver*)
        +run(TransactionSet) Report
        +feed(Transaction)
    }
    class Report {
        -vector~Finding~ findings
        -map~string, RuleStats~ stats
        +countFor(ruleName) int
    }
    class Evaluator {
        +evaluate(Report, labels) map~string, Metrics~
    }

    Analyzer *-- "1..*" Rule
    Analyzer o-- "0..*" AnalysisObserver
    Analyzer ..> TransactionHistory : uses
    Analyzer ..> Report : creates
    Report *-- "0..*" Finding
    Rule ..> Finding : creates
    Evaluator ..> Report : reads
```

**Типи зв'язків (можуть спитати на захисті):**
- `TransactionSet *-- Transaction` — **композиція**: набір володіє транзакціями і знищує їх разом із собою
- `Analyzer *-- Rule` — **композиція** через `unique_ptr`: правила належать аналізатору
- `Analyzer o-- AnalysisObserver` — **агрегація**: спостерігачі (наприклад, вікно) живуть самі по собі,
  аналізатор лише зберігає на них посилання
- `Analyzer ..> TransactionHistory` — **залежність**: використовує, але не зберігає

## 5. Структура репозиторію

```
Argus/
├── code/                  проєкт (у VS Code відкривати саме цю папку)
│   ├── CMakeLists.txt
│   ├── core/              бібліотека логіки, без Qt
│   │   ├── include/argus/
│   │   └── src/
│   ├── app/               Qt-застосунок (MainWindow, моделі таблиць, графіки)
│   ├── tools/fraudgen/    генератор тестових даних
│   ├── tests/             тести (doctest)
│   └── data/              приклади CSV
└── notes/                 цей документ, діаграми, записка
```

## 6. Інтерфейс (Qt)

- **Транзакції**: `QTableView` + власна `TransactionTableModel`, підозрілі рядки підсвічені
- **Правила**: увімкнення та параметри (поріг, вікно часу, коефіцієнт k, довжина циклу)
- **Результати**: таблиця precision / recall, стовпчикова діаграма спрацювань (Qt Charts)
- **Продуктивність**: графік часу роботи `FrequencyRule` і `NaiveFrequencyRule` залежно від кількості транзакцій
- **Живий режим**: `QTimer` подає транзакції по одній, алерти приходять через `AnalysisObserver`
- усі помилки показуються через `QMessageBox`, програма не падає

## 7. План робіт

| Етап | Що зробити | Рівень після етапу |
|---|---|---|
| 1 | `Transaction`, `Account`, `TransactionSet`, `CsvReader`, винятки, тести | — |
| 2 | `ThresholdRule`, обидва `FrequencyRule`, `DeviationRule`, `Analyzer`, `Report`, консольне меню | базовий / достатній |
| 3 | `fraudgen` + сценарії, `Evaluator`, вимір швидкодії | достатній |
| 4 | `CycleRule`, комбіновані правила | високий |
| 5 | Qt-інтерфейс, графіки, живий режим (Observer) | високий |
| 6 | README, CI на GitHub Actions, пояснювальна записка | — |

## 8. Відповідність вимогам методички

| Вимога | Де виконано |
|---|---|
| 2.1 об'єктна модель, інкапсуляція | незмінна `Transaction`, `TransactionHistory` тільки для читання, поля `private` |
| 2.2 успадкування й поліморфізм | `Rule` (7 реалізацій), `FraudScenario`, `AnalysisObserver` |
| 2.3 алгоритми, два способи | ковзне вікно та наївний перегляд, Велфорд, DFS для циклів |
| 2.4 структури даних | `vector`, `unordered_map`-індекси, `deque` для вікна, граф переказів |
| 2.5 файли | CSV на вході, CSV/JSON для звіту, обробка відсутнього, порожнього й зіпсованого файлу |
| 2.6 винятки | ієрархія `ArgusError`, збір помилок парсингу без зупинки |
| 2.7 тестування | звичайні, граничні та помилкові сценарії; генератор з відомою відповіддю |
| 2.8 візуалізація | Qt Charts: спрацювання, метрики, продуктивність |
| Додаткове завдання варіанту | комбінування правил (Composite) і статистика спрацювань у `Report` |
| Патерни (високий рівень) | Strategy, Composite, Observer |
