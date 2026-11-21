# Roadmap

[Українською](uk/roadmap.md)

## 1.0 — current

English and Ukrainian UI, five rules with composites, quality metrics on generated data, live mode, performance
benchmark, light and dark themes. Releases for macOS (DMG), Windows (zip) and Linux (AppImage) are built by
GitHub Actions.

## 1.1 — planned

### Transfer graph
A new tab that draws accounts as nodes and transfers as edges. A cycle found by `CycleRule` is highlighted, and
clicking an account filters the transaction table. This shows the depth-first search visually instead of as text.

### Rule builder
Build composite rules in the window: a tree of AND / OR / weighted nodes with any of the simple rules as leaves.
The tree is saved to and loaded from the rule settings JSON. Today there is one fixed composite rule.

### Drag and drop
Drop a folder or `accounts.csv` / `transactions.csv` onto the window to open it.

### Background benchmark
Run the performance benchmark with `QtConcurrent::run` and `QFutureWatcher`, with a progress bar and cancel button,
so the window never freezes on large sizes.

### Better deviation rule
Keep separate statistics per transaction type (payment, transfer, withdrawal). Transfers and cash withdrawals are
naturally larger than purchases; mixing them is the main source of false alarms today.

### Live language switch
Retranslate the window on the fly (`changeEvent(QEvent::LanguageChange)`) instead of restarting the app.

### Structured findings
Return a reason code and parameters from the core instead of a ready sentence, so translations do not depend on
matching English text.

### Compare rule sets
Run two rule settings on the same data side by side and show what changed: new hits, lost hits, precision and recall.

### Signed builds
Sign and notarize the macOS app and sign the Windows executable, so the first launch needs no extra steps.
