Argus finds suspicious bank transactions with a set of explainable rules and measures how good each rule is on
generated data with known fraud.

## Install

| System | File | How to run |
|---|---|---|
| macOS 13+ (Apple Silicon and Intel) | `Argus-…-macOS.dmg` | open it and drag **Argus** to **Applications** |
| Windows 10/11 (x64) | `Argus-…-Windows-x64.zip` | unzip and run `Argus.exe` |
| Linux (x86_64) | `Argus-…-Linux-x86_64.AppImage` | `chmod +x Argus-*.AppImage`, then run it |

The builds are not signed by Apple or Microsoft, so the first launch needs one extra step:

- **macOS:** right-click Argus in Applications → **Open** → **Open**. If macOS still refuses, run once:
  `xattr -dr com.apple.quarantine /Applications/Argus.app`
- **Windows:** if SmartScreen shows "Windows protected your PC", choose **More info** → **Run anyway**.

## New in 1.1

Transfer graph with money cycles, a rule builder for your own composite rules, comparison of two rule sets, a
deviation rule with five times fewer false alarms, language switch without a restart, drag and drop, and a
background benchmark. Details: `docs/whats-new-1.1.md` in the repository.

## Try it

- **Generate…** creates data with four fraud scenarios (seed 42 gives the numbers from the README).
- **Rule Quality** shows precision, recall and F1 of every rule.
- **Transfers** draws who sends money to whom; money cycles are on red cards.
- **Rules** lets you build composite rules and compare rule sets.
- **Live** streams transactions one by one and raises alerts as they happen.
- **EN / UA** in the header switches the language.
