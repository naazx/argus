---
tags: [argus, uml]
created: 2026-11-09
---

# UML 1 — модель даних

Пов'язані нотатки: [[UML — огляд]], [[UML 2 — правила]], [[UML 5 — файли і JSON]].

```mermaid
classDiagram
    direction LR

    class AccountKind {
        <<enumeration>>
        Personal
        Business
        Merchant
    }
    class TransactionType {
        <<enumeration>>
        Payment
        Transfer
        Withdrawal
        Deposit
    }

    class Account {
        -AccountId id_
        -string owner_
        -AccountKind kind_
        +Account(id, owner, kind)
        +id() AccountId
        +owner() string
        +kind() AccountKind
    }

    class Transaction {
        -string id_
        -Timestamp timestamp_
        -AccountId from_
        -AccountId to_
        -Cents amount_
        -TransactionType type_
        +Transaction(id, timestamp, from, to, amount, type)
        +id() string
        +timestamp() Timestamp
        +from() AccountId
        +to() AccountId
        +amount() Cents
        +type() TransactionType
        -validate()
    }

    class TransactionHistory {
        <<interface>>
        +findAccount(id) Account*
        +outgoing(id) TransactionList*
        +incoming(id) TransactionList*
        +transactionCount() size_t*
    }

    class TransactionSet {
        -deque~Transaction~ transactions_
        -unordered_map~AccountId, Account~ accounts_
        -unordered_map~AccountId, TransactionList~ outgoing_
        -unordered_map~AccountId, TransactionList~ incoming_
        -unordered_map~string, Transaction*~ byId_
        +addAccount(account)
        +add(transaction)
        +checkCanAdd(transaction)
        +findTransaction(id) Transaction
        +transactions() deque~Transaction~
        +accounts() unordered_map
    }

    TransactionHistory <|.. TransactionSet
    TransactionSet *-- "0..*" Transaction : володіє
    TransactionSet *-- "0..*" Account : володіє
    Account --> AccountKind
    Transaction --> TransactionType
```

**Що тут важливо:**
- `Account` і `Transaction` **незмінні**: сеттерів немає, конструктор перевіряє дані й кидає `ValidationError`.
- `TransactionHistory` — **інтерфейс тільки для читання**. Правила отримують саме його, тож змінити дані не можуть
  (принцип розділення інтерфейсів).
- `TransactionSet` реалізує інтерфейс і **володіє** транзакціями й рахунками (композиція). Індекси
  `outgoing_`, `incoming_`, `byId_` зберігають вказівники на транзакції в `deque`, який при рості не переносить
  елементи. Копіювання заборонене, переміщення дозволене.
- Гроші (`Cents`) і час (`Timestamp`) — псевдоніми `int64_t`: копійки і секунди від 1970 року.

## Ієрархія винятків

```mermaid
classDiagram
    class runtime_error {
        <<std>>
    }
    class ArgusError
    class ValidationError
    class FileError {
        -string path_
        +path() string
    }
    class ParseError {
        -string file_
        -size_t line_
        -string reason_
        +file() string
        +line() size_t
        +reason() string
    }
    runtime_error <|-- ArgusError
    ArgusError <|-- ValidationError
    ArgusError <|-- FileError
    ArgusError <|-- ParseError
```

Вікно ловить усі помилки ядра одним `catch (const ArgusError&)`, а де треба — конкретний тип.
