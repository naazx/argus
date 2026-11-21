<p align="center">
  <img src="docs/images/icon.png" width="112" alt="Argus icon">
</p>

<h1 align="center">Argus</h1>

<p align="center">
  Fraud detection for bank transactions with explainable rules — and a way to measure how good each rule is.
</p>

<p align="center">
  <a href="https://github.com/naazx/argus/actions/workflows/ci.yml"><img src="https://github.com/naazx/argus/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <a href="https://github.com/naazx/argus/releases/latest"><img src="https://img.shields.io/github/v/release/naazx/argus?label=download" alt="Download"></a>
  <img src="https://img.shields.io/badge/C%2B%2B-17-blue" alt="C++17">
  <img src="https://img.shields.io/badge/Qt-6-41cd52" alt="Qt 6">
</p>

<p align="center">
  <b>English</b> · <a href="README.uk.md">Українська</a>
</p>

![Argus: transactions with the reasons why they are suspicious](docs/images/en-light-transactions.png)

Argus reads accounts and transactions, runs them through a set of rules — amount threshold, frequency, deviation
from the usual amount, money moving in a cycle — and explains every alert in plain words. It also generates data
with known fraud, so you can see each rule's precision and recall instead of guessing.

Named after Argus Panoptes, the hundred-eyed watchman of Greek myth.

**New in 1.1:** transfer graph, rule builder, rule set comparison, a deviation rule with five times fewer false
alarms, live language switch, drag and drop. [What's new](docs/whats-new-1.1.md).

## Download

Get the file for your system from the [latest release](https://github.com/naazx/argus/releases/latest):

| System | File | How to run |
|---|---|---|
| macOS 13+ (Apple Silicon and Intel) | `Argus-…-macOS.dmg` | open it, drag Argus to Applications; first launch: right-click → **Open** (the app is not notarized) |
| Windows 10/11 (x64) | `Argus-…-Windows-x64.zip` | unzip, run `Argus.exe`; if SmartScreen warns, **More info → Run anyway** |
| Linux (x86_64) | `Argus-…-Linux-x86_64.AppImage` | `chmod +x Argus-*.AppImage` and run it |

Or [build from source](#build-from-source).

## Highlights

- **Explainable rules.** Each alert says why: *"amount 31042.43 exceeds the limit 10000.00 for a personal
  account"*, *"money went around the cycle C → A → B → C in 20 min"*.
- **Build your own rules.** AND, OR and weighted-vote rules made of the simple ones, nested into trees, edited in the
  app and saved as JSON. Compare any two rule sets on the same data.
- **See the money move.** The Transfers tab draws accounts and transfers as a graph; money cycles stand out on
  their own cards. Click an account to see its transactions.
- **Measured, not guessed.** A generator injects four fraud scenarios — card testing, account takeover, money
  mule, carousel — with ground-truth labels; the Rule Quality tab shows precision, recall and F1.
- **Live mode.** Transactions stream in one by one; alerts appear as they happen.
- **Two algorithms, one benchmark.** The frequency rule exists as an O(n) sliding window and an O(n²) naive scan;
  the Performance tab plots both.
- **Robust input.** Damaged CSV lines do not stop loading — they are listed with line numbers. Drop a folder or
  files onto the window to open them.
- **English and Ukrainian UI** switched on the fly, **light and dark themes**.

## Results

Generated data, seed 42: 1 153 transactions, 75 of them fraudulent.

| | False alarms | Precision | Recall | F1 |
|---|---:|---:|---:|---:|
| All rules, 1.0 | 56 | 43 % | 56 % | 0.49 |
| All rules, 1.1 (deviation per transaction type) | 11 | 79 % | 55 % | 0.65 |
| Composite *"deviation **and** amount ≥ 2 000"* instead of plain deviation | **1** | **98 %** | 55 % | **0.70** |

Transfers and cash withdrawals are naturally larger than purchases, so comparing them with the account's average
purchase raised most false alarms; 1.1 keeps separate statistics per transaction type. On 128 000 transactions the
sliding window is **68× faster** than the naive scan with identical results.
Details: [rules and algorithms](docs/algorithms.md).

![Transfer graph with money cycles](docs/images/en-dark-transfers.png)

<table>
  <tr>
    <td><img src="docs/images/en-light-rules.png" alt="Rule builder"></td>
    <td><img src="docs/images/en-light-compare.png" alt="Comparing two rule sets"></td>
  </tr>
  <tr>
    <td><img src="docs/images/en-light-quality.png" alt="Rule quality"></td>
    <td><img src="docs/images/en-dark-live.png" alt="Live mode, dark theme"></td>
  </tr>
  <tr>
    <td colspan="2"><img src="docs/images/en-dark-performance.png" alt="Performance benchmark"></td>
  </tr>
</table>

## How it works

```
CSV files / generator ──► TransactionSet ──► Analyzer ──► Report ──► Qt UI
                                               │
                                     for each transaction, in time order:
                                     ask every Rule → Finding (score, reason)
```

- **Core** (`code/core`, library `argus_core`): plain C++17, no Qt — model, rules, analyzer, metrics, generator,
  CSV and JSON parsers written from scratch.
- **App** (`code/app`): Qt 6 Widgets and Charts; only displays what the core computed.
- A rule sees a read-only view of the past only, so batch analysis and live mode give identical results.
- Findings are structured (reason code, arguments, child findings), so the UI translates them without parsing text.
- Strategy (rules), Composite (composite rules), Observer (live mode), Template Method, Factory Method.
- The transfer graph uses a force-directed layout (Fruchterman–Reingold), deterministic and computed per connected
  part; the benchmark runs on a worker thread with QtConcurrent.

More: [architecture](docs/architecture.md) with UML diagrams · [rules and algorithms](docs/algorithms.md) ·
[what's new in 1.1](docs/whats-new-1.1.md) · [roadmap](docs/roadmap.md).

## Build from source

Requirements: CMake 3.21+, a C++17 compiler, Qt 6.8 or newer with Charts and Svg (CI and releases use 6.10).

```bash
cmake -S code -B build -DCMAKE_PREFIX_PATH=~/Qt/6.10.2/macos -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build
open build/app/Argus.app        # macOS; ./build/app/Argus elsewhere
```

Core and tests only, without Qt (this is what CI runs on Linux and macOS):

```bash
cmake -S code -B build -DARGUS_BUILD_APP=OFF && cmake --build build && ctest --test-dir build
```

Packages: `scripts/package-macos.sh` (DMG), `scripts/package-windows.ps1` (zip), `scripts/package-linux.sh`
(AppImage). The release workflow builds all three on every `v*` tag.

Generate a data set without the window:

```bash
./build/tools/argus_fraudgen ~/Desktop/fraud-data 42
```

## Data format

```
accounts.csv:     id,owner,kind                      kind: personal, business, merchant
transactions.csv: id,timestamp,from,to,amount,type   type: payment, transfer, withdrawal, deposit
labels.csv:       transaction_id,scenario            optional: which transactions are fraud
```

Time is `YYYY-MM-DD HH:MM:SS`, amounts use a dot or a comma. Rule settings and reports are JSON.
Examples: [`code/data/`](code/data/).

## Project layout

| Folder | Contents |
|---|---|
| `code/core/` | the library: model, rules, analysis, generator, files |
| `code/app/` | the Qt app, translations, icon, screenshot tool |
| `code/tools/` | `argus_fraudgen` command-line generator |
| `code/tests/` | 108 doctest test cases |
| `code/data/` | sample data and rule settings |
| `docs/` | architecture, algorithms, UML, roadmap; `docs/uk/` in Ukrainian |
| `docs/coursework/` | the original coursework report and code listing (Ukrainian, PDF) |
| `scripts/` | packaging for macOS, Windows and Linux |

## Background

Argus began as a 2nd-year OOP coursework at Lviv Polytechnic (2026) and was then turned into this portfolio
project. The original report is kept in [docs/coursework](docs/coursework/).
