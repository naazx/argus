# Roadmap

[Українською](uk/roadmap.md)

## 1.0

English and Ukrainian UI, five rules with composites, quality metrics on generated data, live mode, performance
benchmark, light and dark themes. Releases for macOS (DMG), Windows (zip) and Linux (AppImage) are built by GitHub
Actions.

## 1.1 — current

Everything planned for 1.1 except signed builds: [what's new](whats-new-1.1.md).

- Transfer graph with money cycles highlighted, click-through to transactions
- Rule builder for composite rules (AND / OR / weighted trees), saved in the settings JSON
- Comparing two rule sets on the same data
- Deviation rule with statistics per transaction type: 11 false alarms instead of 56
- Structured findings: reason codes and arguments instead of ready sentences
- Language switch without a restart, drag and drop, benchmark in the background with progress and cancel

## Later

- **Signed builds.** Notarize the macOS app and sign the Windows executable (needs a paid Apple Developer account and
  a code-signing certificate), so the first launch needs no extra step.
