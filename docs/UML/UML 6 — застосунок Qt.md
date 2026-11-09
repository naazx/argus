---
tags: [argus, uml, qt]
created: 2026-11-09
---

# UML 6 — застосунок Qt

Пов'язані нотатки: [[UML — огляд]], [[UML 3 — аналіз і результати]], [[UML 7 — послідовності]].

Класи Qt (сіра група) — базові, з бібліотеки; наші класи від них наслідуються.

```mermaid
classDiagram
    class QMainWindow {
        <<Qt>>
    }
    class QWidget {
        <<Qt>>
    }
    class QFrame {
        <<Qt>>
    }
    class QAbstractTableModel {
        <<Qt>>
    }
    class QSortFilterProxyModel {
        <<Qt>>
    }

    class Themeable {
        <<interface>>
        +applyTheme(theme)*
    }
    class AnalysisObserver {
        <<interface>>
        +onTransactionAnalyzed(tx, findings)*
    }

    class MainWindow {
        -unique_ptr~TransactionSet~ data_
        -unique_ptr~Report~ report_
        -unique_ptr~Labels~ labels_
        -RuleSettings settings_
        -vector~Themeable*~ themeables_
        -showDataset(data, labels, title)
        -applySettings(settings)
        -showResults(data, report, labels)
        -setThemeChoice(choice)
        -applyCurrentTheme()
    }
    class TransactionsPage {
        +setSource(data, report, labels)
        +applyTheme(theme)
        -showDetails(index)
    }
    class LivePage {
        -unique_ptr~Analyzer~ analyzer_
        -QTimer* timer_
        +setSource(data, settings)
        +onTransactionAnalyzed(tx, findings)
        +applyTheme(theme)
        -step()
    }
    class RulesPage {
        +setSettings(settings)
        +settings() RuleSettings
        +settingsApplied(settings) signal
    }
    class QualityPage {
        +showQuality(quality, coverage)
        +showNoLabels()
        +applyTheme(theme)
    }
    class PerformancePage {
        +applyTheme(theme)
        -runBenchmark()
    }

    class TransactionTableModel {
        +setSource(data, report, labels)
        +setColors(background, danger, accent)
        +rowCount() int
        +columnCount() int
        +data(index, role) QVariant
        +headerData(section, orientation, role) QVariant
    }
    class TransactionFilterModel {
        +setSearchText(text)
        +setOnlySuspicious(only)
        #filterAcceptsRow(row, parent) bool
    }

    class Theme {
        -Kind kind_
        -ThemeColors colors_
        +light()$ Theme
        +dark()$ Theme
        +colors() ThemeColors
        +styleSheet() QString
        +palette() QPalette
        +icon(name) QIcon
    }
    class KpiCard {
        +setValue(value, hint, tone)
    }
    class AlertCard

    QMainWindow <|-- MainWindow
    QWidget <|-- TransactionsPage
    QWidget <|-- LivePage
    QWidget <|-- RulesPage
    QWidget <|-- QualityPage
    QWidget <|-- PerformancePage
    QFrame <|-- KpiCard
    QFrame <|-- AlertCard
    QAbstractTableModel <|-- TransactionTableModel
    QSortFilterProxyModel <|-- TransactionFilterModel

    Themeable <|.. TransactionsPage
    Themeable <|.. LivePage
    Themeable <|.. QualityPage
    Themeable <|.. PerformancePage
    AnalysisObserver <|.. LivePage

    MainWindow *-- TransactionsPage
    MainWindow *-- LivePage
    MainWindow *-- RulesPage
    MainWindow *-- QualityPage
    MainWindow *-- PerformancePage
    MainWindow *-- "4" KpiCard
    MainWindow o-- "4" Themeable : перефарбовує
    MainWindow ..> Theme : застосовує
    TransactionsPage *-- TransactionTableModel
    TransactionsPage *-- TransactionFilterModel
    TransactionFilterModel --> TransactionTableModel : джерело
    LivePage *-- "0..*" AlertCard
    RulesPage ..> MainWindow : сигнал settingsApplied
```

**Що тут важливо:**
- **Наслідування від класів Qt**: вікно — нащадок `QMainWindow`, сторінки — `QWidget`, модель таблиці —
  `QAbstractTableModel` з перевизначеними віртуальними методами, фільтр — `QSortFilterProxyModel`.
- **Множинне наслідування з інтерфейсами**: `LivePage` — `QWidget` і водночас `AnalysisObserver` і `Themeable`,
  як `extends` + `implements` у Java.
- **Власність у Qt**: віджети створюються з батьком і знищуються разом з ним (дерево батьків і дітей), тому на
  діаграмі це композиція. Дані (`TransactionSet`, `Report`, `Labels`) належать `MainWindow` через `unique_ptr`,
  а сторінки й моделі лише дивляться на них через `const`-вказівники.
- **Поліморфізм через `Themeable`**: вікно викликає `applyTheme` у всіх сторінок зі списку `themeables_`, не
  знаючи, що кожна з них перефарбовує.
- **Власний сигнал**: `RulesPage` випускає `settingsApplied`, а `MainWindow` підписаний на нього через `connect`
  (Observer засобами Qt).
