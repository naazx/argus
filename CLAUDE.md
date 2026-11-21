# Argus

Portfolio project: fraud detection for bank transactions, C++17 and Qt 6 Widgets, CMake. It started as an OOP
coursework (Lviv Polytechnic, 2026); `docs/coursework/` keeps that report and is frozen.

- Logic lives in `code/core/` (library `argus_core`, standard library only, no Qt). The Qt app in `code/app/`
  (static library `argus_ui` + `Argus.app`) only shows it.
- Code principles: classic OOP (abstract classes, interfaces as pure virtual classes), RAII and `unique_ptr`
  ownership, Qt parent-child ownership, no singletons or globals, exceptions from the `ArgusError` hierarchy.
- English is the main language of code, comments, docs and UI. Ukrainian is a translation:
  - UI: every string goes through `tr()`; after changing UI text run the `Argus_lupdate` target and fill
    `code/app/translations/argus_uk.ts`. Rule names and finding reasons from the core are translated in
    `DisplayText.cpp` from the finding's reason code and arguments — add a case there for every new `ReasonCode`.
  - Docs: `README.md` ↔ `README.uk.md`, `docs/*.md` ↔ `docs/uk/*.md`.
- Comments are few and short: one line, only where the code does not speak for itself.
- Docs: `docs/architecture.md`, `docs/algorithms.md`, `docs/roadmap.md`, UML sources in `docs/uml/*.puml` rendered
  to SVG with `plantuml -tsvg`. Screenshots in `docs/images/` come from `build/debug/app/argus_screenshots <dir> en|uk`.
- Checks, from `code/`: `cmake --preset debug && cmake --build --preset debug && ctest --preset debug`.
- Work for a new version goes on a `release/X.Y` branch in small commits (every commit builds and passes the
  tests) and lands in `main` through one pull request per version; small fixes may go straight to `main`.
- Release: bump `project(Argus VERSION …)` in `code/CMakeLists.txt`, push a `vX.Y.Z` tag; the release workflow
  builds macOS, Windows and Linux packages with `scripts/package-*` and publishes them with `docs/release-notes.md`.
- The owner's Obsidian vault `mind/Argus` holds the Ukrainian coursework-era notes as an archive; it is no longer
  synced from `docs/`.
