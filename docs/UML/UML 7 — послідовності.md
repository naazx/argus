---
tags: [argus, uml]
created: 2026-11-09
---

# UML 7 — послідовності

Діаграми послідовності: хто кого викликає і в якому порядку. Час іде згори вниз.

Пов'язані нотатки: [[UML — огляд]], [[UML 3 — аналіз і результати]], [[UML 6 — застосунок Qt]].

## Відкрити папку з даними

```mermaid
sequenceDiagram
    actor User as Користувач
    participant W as MainWindow
    participant L as DatasetLoader
    participant C as CsvReader
    participant F as RuleFactory
    participant A as Analyzer
    participant P as Вкладки

    User->>W: «Відкрити папку…» (⌘O)
    W->>L: load(accounts.csv, transactions.csv)
    loop кожен рядок файлу
        L->>C: next(row)
        C-->>L: поля рядка або ParseError
    end
    L-->>W: LoadResult (дані + проблеми)
    W->>F: create(settings)
    F-->>W: Analyzer з правилами
    W->>A: run(дані)
    A-->>W: Report
    W->>P: showResults(дані, звіт, мітки)
    W-->>User: картки-показники, таблиця, діалог з проблемами (якщо є)
```

## Живий режим: одна транзакція

```mermaid
sequenceDiagram
    participant T as QTimer
    participant LP as LivePage
    participant A as Analyzer
    participant S as TransactionSet (seen)
    participant R as Rule (кожне)

    T->>LP: timeout
    LP->>A: feed(транзакція)
    A->>S: checkCanAdd(транзакція)
    loop кожне правило
        A->>R: inspect(транзакція, seen)
        R-->>A: Finding або нічого
    end
    A->>A: report.add(спрацювання)
    A->>S: add(транзакція)
    A->>LP: onTransactionAnalyzed(транзакція, спрацювання)
    Note over LP: LivePage — спостерігач (AnalysisObserver):<br/>оновлює прогрес і додає AlertCard
```

Сторінка не розбирає результат `feed`: вона дізнається про нього як спостерігач. Перевірка `checkCanAdd` іде
**до** правил, щоб правила з пам'яттю не запам'ятали відхилену транзакцію.

## Застосувати нові налаштування правил

```mermaid
sequenceDiagram
    actor User as Користувач
    participant RP as RulesPage
    participant W as MainWindow
    participant F as RuleFactory
    participant A as Analyzer

    User->>RP: «Застосувати»
    RP-->>W: сигнал settingsApplied(налаштування)
    W->>F: create(налаштування)
    alt параметри некоректні
        F-->>W: ValidationError
        W-->>User: діалог з помилкою, старі налаштування лишаються
    else усе гаразд
        F-->>W: новий Analyzer
        W->>A: run(поточні дані)
        A-->>W: новий Report
        W->>W: showResults, updateSummary
    end
```

## Перемкнути тему

```mermaid
sequenceDiagram
    actor User as Користувач
    participant W as MainWindow
    participant Q as QApplication
    participant P as Themeable (кожна сторінка)

    User->>W: «Темна» (кнопка або меню)
    W->>W: QSettings: зберегти вибір
    W->>Q: setPalette, setStyleSheet(Theme::dark())
    W->>W: перемалювати іконки
    loop кожна сторінка зі списку themeables_
        W->>P: applyTheme(тема)
        Note over P: графіки, кольори моделі, іконки кнопок
    end
```
