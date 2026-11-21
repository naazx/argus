# Rules and algorithms

[Українською](uk/algorithms.md)

Every rule answers one question: *is this transaction suspicious, given everything that happened before it?*
It returns either nothing or a `Finding` with a score from 0 to 1, a reason code with its arguments (and the findings
of child rules for composite rules), and the English sentence built from them.

## Rules

| Rule | Fires when | Default parameters | Algorithm |
|---|---|---|---|
| Threshold | one amount is above the limit for the sender's account kind | 10 000 personal, 100 000 business and merchant | comparison, O(1) |
| Frequency | too many transactions from one account in a short window | more than 3 in 60 s | sliding window, O(1) amortized |
| Deviation | the amount is far above usual for this account and transaction type | z-score > 3 with at least 3 past transactions of the type | Welford's online mean and variance, O(1) |
| Cycle | money goes around a loop of accounts A → B → C → A | 3 to 5 accounts within 6 hours | depth-first search with backtracking |
| Unusual large amount | deviation **and** an amount of at least 2 000 | composite (`AllOfRule`), editable in the rule builder | asks both child rules |

### Frequency: two implementations

`FrequencyRule` keeps a `std::deque` of recent times per account. A new transaction is pushed to the back, times
older than the window are popped from the front, the deque size is the answer. Each time is pushed and popped once,
so the whole analysis is O(n).

`NaiveFrequencyRule` scans the whole account history each time: O(k) per transaction, O(n²) overall. Both give the
same results (a test checks it on 3 000 random transactions); the Performance tab measures the difference.

Release build, Apple M4, median of 7 runs, 4 accounts:

| Transactions | Sliding window, ms | Naive scan, ms | Speed-up |
|---:|---:|---:|---:|
| 2 000 | 0.5 | 0.7 | 1.4× |
| 8 000 | 1.2 | 5.4 | 4.7× |
| 16 000 | 2.1 | 20.6 | 9.6× |
| 32 000 | 4.5 | 82.8 | 18.3× |
| 64 000 | 9.2 | 333.3 | 36.3× |
| 128 000 | 19.7 | 1 338.1 | 68.0× |

Twice the data takes twice as long for the sliding window and four times as long for the naive scan.

### Deviation: Welford's algorithm

For every account and transaction type (payment, transfer, withdrawal) the rule keeps a running count, mean and sum of squared differences (`RunningStats`) and updates
them in one pass, without storing past amounts:

```
count += 1
delta  = x − mean
mean  += delta / count
m2    += delta · (x − mean)
σ      = sqrt(m2 / (count − 1))
z      = (x − mean) / σ
```

With σ = 0 (all past amounts equal) z is undefined, and the rule does not fire.

Separate statistics per type matter: transfers and cash withdrawals are naturally larger than purchases, and in 1.0,
when one statistic covered everything, they caused 56 false alarms on seed 42. Per type it is 11. The switch is in the
Rules tab (`"perType"` in the settings JSON).

### Cycle: depth-first search

Transfers form a directed graph of accounts. When a transfer A → B arrives, the rule searches from B along later
outgoing transfers back to A, within the time window and the length limit. History is ordered by time, so
`std::lower_bound` finds the first transfer that is not earlier than the current one. Dead ends are abandoned
(backtracking), and accounts already on the path are skipped.

### Composite rules

`CompositeRule` is itself a `Rule` and owns child rules with weights. Its `inspect` is `final`: it asks every child
(children with memory must see every transaction) and lets the subclass combine the answers:

- `AllOfRule`: fires when all children fire;
- `AnyOfRule`: when at least one does;
- `WeightedRule`: when the weighted average score reaches a threshold.

Composites nest, so `(A and B) or C` is a tree of rules. The rule builder edits such trees (`RuleNode` in
`RuleSettings`), and `RuleFactory` turns them into rule objects recursively. In the settings JSON:

```json
"composites": [
  { "kind": "all", "name": "Unusual large amount",
    "children": [ { "kind": "deviation" }, { "kind": "minAmount", "amount": "2000.00" } ] }
]
```

## Measuring quality

The generator injects four fraud scenarios into normal activity and labels every fraudulent transaction:

| Scenario | What it looks like |
|---|---|
| Card testing | 4–6 tiny payments (1–5) at one shop seconds apart, then a large one (5 000–20 000) |
| Account takeover | 1–2 large transfers (15 000–50 000) from a victim to a new account |
| Money mule | a business sends 40 000–90 000 to a new account, which splits it into 4–6 quick transfers |
| Carousel | 3–5 new accounts pass money around a loop, amounts below the threshold |

`Evaluator` compares the report with the labels: precision is the share of hits that are fraud, recall is the share
of fraud that was found, F1 combines both.

Seed 42: 76 accounts, 1 153 transactions, 75 of them fraudulent.

| Rule | Hits | False alarms | Missed | Precision | Recall | F1 |
|---|---:|---:|---:|---:|---:|---:|
| Threshold | 7 | 0 | 68 | 100 % | 9 % | 0.17 |
| Frequency | 16 | 0 | 59 | 100 % | 21 % | 0.35 |
| Deviation | 5 | 11 | 70 | 31 % | 7 % | 0.11 |
| Cycle | 16 | 0 | 59 | 100 % | 21 % | 0.35 |
| Unusual large amount | 5 | 1 | 70 | 83 % | 7 % | 0.12 |
| **All rules combined** | 41 | 11 | 34 | 79 % | 55 % | 0.65 |
| **All without plain deviation** | 41 | 1 | 34 | **98 %** | 55 % | **0.70** |

The plain deviation rule still raises most false alarms. The composite "deviation **and** large amount" keeps the
useful part of it; dropping the plain rule lifts the precision of all rules to 98 % without losing recall
(`code/data/rules-precise.json`). The Compare With… button shows exactly which transactions change.

In 1.0, with one statistic per account, the same data gave 56 false alarms and a precision of 43 % (F1 0.49).

## Supporting algorithms

- **CSV** is read by a small state machine: quoted fields, `""` inside quotes, commas in quotes, BOM and `\r\n`
  from Excel. A damaged line becomes a `ParseError` with its line number; reading continues.
- **JSON** (rule settings, reports) is parsed by recursive descent with a depth limit of 64, full string escapes
  including surrogate pairs, and errors with line and column.
- **Dates** are converted to and from days since 1970 with Howard Hinnant's civil-date algorithm, independent of
  the system time zone.
- **Money** is parsed by hand into integer cents: `std::stod` would accept `12abc` and bring back rounding errors.
