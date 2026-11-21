Argus finds suspicious bank transactions with a set of explainable rules and measures how good each rule is on
generated data with known fraud.

## Install on macOS

1. Download `Argus-<version>-macOS.dmg` below and open it.
2. Drag **Argus** to **Applications**.
3. The app is not notarized by Apple, so the first launch needs one extra step: right-click Argus in Applications,
   choose **Open**, then **Open** again. If macOS still refuses, run once in Terminal:
   `xattr -dr com.apple.quarantine /Applications/Argus.app`

Universal build: Apple Silicon and Intel, macOS 13 or later.

## Try it

- **Generate…** creates data with four fraud scenarios (seed 42 gives the numbers from the README).
- **Rule Quality** shows precision, recall and F1 of every rule.
- **Live** streams transactions one by one and raises alerts as they happen.
- **EN / UA** in the header switches the language.
