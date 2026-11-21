# Architecture

[Українською](uk/architecture.md)

Argus is split into a plain C++17 library with all the logic and a thin Qt 6 app that only shows its results.

![Architecture](uml/architecture.svg)

| Part | Target | What it is |
|---|---|---|
| `code/core` | `argus_core` | data model, rules, analysis, quality metrics, data generator, CSV/JSON. Standard library only, no Qt |
| `code/app` | `argus_ui` + `Argus.app` | main window, five tabs, table models, themes, translations |
| `code/tools` | `argus_fraudgen` | command-line generator: writes a labeled data set to a folder |
| `code/tests` | `argus_tests` | 108 doctest test cases, 6640 assertions |

Because the core does not know about Qt, it is tested and built on Linux and macOS in CI without installing Qt.

## Core classes

![Core class overview](uml/class-overview.svg)

| Class | Responsibility |
|---|---|
| `Account`, `Transaction` | immutable domain objects; the constructor validates and throws `ValidationError` |
| `TransactionHistory` | read-only interface to the past: account lookup, outgoing and incoming transactions |
| `TransactionSet` | implements `TransactionHistory`, owns accounts and transactions, keeps indexes |
| `Rule` | abstract rule: a name and the pure virtual `inspect(transaction, history)` |
| `ThresholdRule`, `FrequencyRule`, `DeviationRule`, `CycleRule` | concrete rules ([algorithms](algorithms.md)) |
| `CompositeRule` → `AllOfRule`, `AnyOfRule`, `WeightedRule` | a rule made of rules |
| `Analyzer` | feeds transactions through the rules in time order, notifies observers, builds a `Report` |
| `AnalysisObserver` | interface notified about every analyzed transaction (used by live mode) |
| `Report`, `Finding` | the result: which rule fired on which transaction, with a score, a reason code with arguments and the findings of child rules |
| `RuleSettings`, `RuleNode`, `RuleFactory` | rule parameters, composite rule trees, and building an `Analyzer` from them |
| `compareRuleSets` | runs two rule settings on the same data and reports the difference |
| `TransferGraph` | accounts and transfers as a graph with cycles marked, and its force-directed layout |
| `Evaluator`, `Labels` | precision, recall and F1 against known answers |
| `DataGenerator`, `FraudScenario` | synthetic data with four injected fraud scenarios |
| `CsvReader`, `JsonParser`, `ReportWriter` | file formats |
| `ArgusError` → `ValidationError`, `FileError`, `ParseError` | error hierarchy |

More detail: [model](uml/class-model.svg), [rules](uml/class-rules.svg), [composite rules](uml/class-composite.svg),
[analysis](uml/class-analysis.svg), [errors](uml/class-errors.svg), [live page](uml/class-live-page.svg),
[use cases](uml/use-cases.svg).

## Design decisions

- **Rules see only the past.** `Analyzer::feed` asks every rule about a transaction first and adds it to the history
  after, so batch analysis behaves exactly like a live stream. Batch `run` is built on `start` + `feed`.
- **Rules get a read-only view.** `inspect` takes `const TransactionHistory&`, so a rule cannot change the data.
- **Money is integer cents** (`std::int64_t`), time is seconds since 1970. No floating-point rounding in amounts.
- **Immutability and validation in constructors.** An invalid transaction cannot exist; the rules never re-check it.
- **Ownership with `std::unique_ptr`** and Qt parent-child; no `new`/`delete` pairs, no singletons, no globals.
- **Errors are exceptions** with a small hierarchy. Damaged CSV lines do not stop loading: they are collected with
  line numbers and shown in a dialog.

## Design patterns

| Pattern | Where | Why |
|---|---|---|
| Strategy | `Rule` and its subclasses | rules are interchangeable; `Analyzer` does not know which one runs |
| Composite | `CompositeRule` | a composite rule is a rule made of rules, nested to any depth |
| Observer | `AnalysisObserver`, `LivePage`; Qt signals and slots | the window learns about every transaction, the core does not depend on the UI |
| Template Method | `CompositeRule::inspect` (`final`) → `combine`; `ReportWriter::write` | the algorithm skeleton is fixed, one step varies |
| Factory Method | `ReportWriter::forFile` | picks the CSV or JSON writer by file extension |

## Sequences

Opening data: loading, damaged lines, building the analyzer and running it.

![Open data](uml/sequence-open-data.svg)

Live mode: a `QTimer` feeds one transaction per tick, the analyzer notifies the page as an observer.

![Live mode](uml/sequence-live-mode.svg)

## App

- `MainWindow` owns the data, the report and five tab pages; each page is a `QWidget` that only displays.
- The transaction table is a `QAbstractTableModel` with a `QSortFilterProxyModel` for search and filtering.
- Themes: a `Theme` object generates the stylesheet and chart colors; pages implement `Themeable`.
- Translations: English is the source language; `translations/argus_uk.ts` holds Ukrainian. Rule names and finding
  reasons come from the core in English and are translated in the app by known patterns.
- The UI is the static library `argus_ui`, so both `Argus.app` and `argus_screenshots` (renders every tab to PNG
  for this documentation) link the same code.
- Switching the language rebuilds the menus, toolbar and tabs with the new `QTranslator`; data, report, settings and
  the open tab are kept by `MainWindow`.
- The Transfers tab (`GraphPage`, `TransferGraphView`) paints the graph with `QPainter`; the Rules tab hosts the
  `RuleBuilder` tree editor and opens `CompareDialog`.
- The benchmark runs on a worker thread (`QtConcurrent::run` + `QFutureWatcher`); each measured size is posted back
  to the page with a queued call, and a shared atomic flag cancels it.
