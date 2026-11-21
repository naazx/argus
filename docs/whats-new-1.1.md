# What's new in Argus 1.1

[Українською](uk/whats-new-1.1.md)

Version 1.0 turned a coursework project into an app you can download. Version 1.1 makes it a better tool: you can
see the money moving, build your own rules, compare rule sets, and the deviation rule raises five times fewer false
alarms. Everything on the 1.0 roadmap that does not need paid certificates is done.

![Transfers tab](images/en-dark-transfers.png)

## Transfer graph

A new **Transfers** tab draws every account that sends or receives a transfer as a node and every pair of accounts
as a curved arrow; thicker arrows carry more transfers.

- Accounts touched by a suspicious transfer get a red halo.
- Money cycles found by the cycle rule are separate parts of the graph, so each one is drawn on its own red card
  ("money cycle · 5 accounts"); the main network takes the rest of the space.
- Hover an account to see its owner and how much it sent; click it to jump to its transactions.

**How it works.** The core builds a `TransferGraph` from the transactions and the report: nodes, edges with counts
and totals, and the edges of every cycle a `Cycle` finding reports. The layout is Fruchterman–Reingold (connected
nodes attract, all nodes repel, the movement "cools down" step by step) run separately for every connected part,
starting from a circle instead of random positions — the same data always gives the same picture. The layout knows
the width/height ratio of the view and is recomputed when the window is resized, so shapes are never stretched.

## Rule builder

The fixed "unusual large amount" rule is now one example of **composite rules you build yourself** on the Rules tab:

- **New Rule** creates an AND, OR or weighted-vote rule;
- **Add Condition** adds a simple rule (threshold, frequency, deviation, cycle), "amount at least …", or a nested
  group;
- double-click a name, an amount, a threshold or a weight to change it.

The tree is saved to and loaded from the rule settings JSON (`"composites": [...]`). Files from 1.0 still load: their
fixed rule becomes the first composite.

![Rule builder](images/en-light-rules.png)

## Comparing rule sets

**Compare With…** on the Rules tab runs the current rules and any saved settings file on the same data and shows:
how many transactions each finds, what each finds alone (with the fraud scenario next to real fraud), and precision,
recall and F1 when the answers are known.

![Comparison](images/en-light-compare.png)

## A better deviation rule

The deviation rule used to compare every transaction with the account's average amount — so ordinary transfers and
cash withdrawals, which are naturally larger than purchases, looked unusual. Now it keeps **separate statistics per
transaction type**: a transfer is compared with past transfers, a purchase with past purchases. It can be switched off
in the Rules tab.

Seed 42, all default rules:

| | False alarms | Precision | Recall | F1 |
|---|---:|---:|---:|---:|
| 1.0 — one statistic per account | 56 | 43 % | 56 % | 0.49 |
| **1.1 — statistics per type** | **11** | **79 %** | 55 % | **0.65** |
| 1.1 without the plain deviation rule | 1 | 98 % | 55 % | 0.70 |

## Smoother app

- **Language switch without a restart.** EN / UA rebuilds the window in the new language at once; data, report,
  rule settings and the open tab stay.
- **Drag and drop.** Drop a folder or a CSV file to open data, or a JSON file to load rule settings.
- **Benchmark in the background.** The performance benchmark runs on a worker thread (`QtConcurrent`) with a progress
  bar and a Cancel button; the chart grows point by point. It now goes up to 128 000 transactions, where the sliding
  window is **68×** faster than the naive scan.

## Under the hood

- **Structured findings.** A `Finding` carries a reason code, its arguments and the findings of child rules; the
  English sentence is built from them. The UI translates reasons from the code instead of parsing English text.
- New core classes, all covered by tests: `TransferGraph`, `RuleNode` (composite rule trees) and `compareRuleSets`.
- 108 test cases, 6 640 assertions. CI tests the core with GCC, Clang and MSVC and builds the app; every release
  is built for macOS, Windows and Linux and smoke-tested.

## Not done

**Signed builds.** Notarizing the macOS app needs a paid Apple Developer account, and signing the Windows build needs
a code-signing certificate. Until then the first launch needs one extra click (see the release notes).
