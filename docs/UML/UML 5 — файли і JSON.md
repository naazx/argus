---
tags: [argus, uml]
created: 2026-11-09
---

# UML 5 — файли і JSON

Пов'язані нотатки: [[UML — огляд]], [[UML 1 — модель даних]], [[UML 3 — аналіз і результати]].

```mermaid
classDiagram
    class CsvReader {
        -ifstream input_
        -string fileName_
        -vector~string~ header_
        -size_t lineNumber_
        +CsvReader(path, expectedHeader)
        +next(row) bool
        +empty() bool
        -splitLine(line) vector~string~
    }
    class CsvRow {
        <<struct>>
        +size_t line
        +vector~string~ fields
    }
    class DatasetLoader {
        +load(accountsFile, transactionsFile) LoadResult
        +loadLabels(labelsFile, problems) Labels
        -loadAccounts(file, result)
        -loadTransactions(file, result)
    }
    class LoadResult {
        <<struct>>
        +TransactionSet data
        +vector~ParseError~ problems
    }
    class DatasetWriter {
        +write(directory, data, labels)
        +quote(field)$ string
    }

    class ReportWriter {
        <<abstract>>
        +write(file, report, data)
        +forFile(file)$ unique_ptr~ReportWriter~
        #writeTo(out, report, data)*
    }
    class CsvReportWriter {
        #writeTo(out, report, data)
    }
    class JsonReportWriter {
        #writeTo(out, report, data)
    }

    class JsonValue {
        -Type type_
        -bool bool_
        -double number_
        -string string_
        -vector~JsonValue~ items_
        -vector~string~ keys_
        +array()$ JsonValue
        +object()$ JsonValue
        +asNumber() double
        +asString() string
        +push(value)
        +set(key, value)
        +find(key) JsonValue
        +dump(indent) string
        +parse(text, source)$ JsonValue
    }
    class JsonParser {
        -string text_
        -size_t pos_
        +parse() JsonValue
        -parseValue(depth) JsonValue
        -parseObject(depth) JsonValue
        -parseArray(depth) JsonValue
        -parseString() string
        -parseNumber() JsonValue
    }
    class RuleSettingsFile {
        +save(file, settings)
        +load(file) RuleSettings
        +toJson(settings)$ JsonValue
        +fromJson(json)$ RuleSettings
    }

    DatasetLoader ..> CsvReader : читає рядки
    CsvReader ..> CsvRow : повертає
    DatasetLoader ..> LoadResult : створює
    ReportWriter <|-- CsvReportWriter
    ReportWriter <|-- JsonReportWriter
    JsonReportWriter ..> JsonValue
    CsvReportWriter ..> DatasetWriter : quote
    JsonValue *-- "0..*" JsonValue : елементи масиву й поля
    JsonValue ..> JsonParser : parse
    JsonParser ..> JsonValue : будує дерево
    RuleSettingsFile ..> JsonValue
```

**Що тут важливо:**
- **Одна відповідальність**: `CsvReader` лише ділить рядок на поля (скінченний автомат для лапок), `DatasetLoader`
  будує з полів об'єкти. Тому `labels.csv` читається тим самим `CsvReader` без змін.
- **Template Method і фабричний метод**: `ReportWriter::write` однаковий для всіх форматів і викликає `writeTo`
  нащадка; статичний `forFile` вибирає нащадка за розширенням файлу.
- **`JsonValue` містить `JsonValue`** — рекурсивна структура (дерево), композиція сама з собою.
- **`JsonParser` — рекурсивний спуск**: на кожне правило граматики JSON свій метод.
- Помилки — класи з ієрархії `ArgusError` ([[UML 1 — модель даних]]): `FileError`, `ParseError` з рядком і
  стовпчиком, `ValidationError`.
