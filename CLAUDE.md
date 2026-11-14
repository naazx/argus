# Argus

Курсовий з ООП (варіант 7), C++17 і Qt 6 Widgets, CMake.

- Before writing code, read `docs/Принципи коду.md`: classic OOP (classes, inheritance, abstract classes, interfaces as pure virtual classes), RAII and `unique_ptr` ownership, SOLID, no singletons or globals. If a change does not fit, update that note in the same change.
- Logic lives in `code/core/` (library `argus_core`, standard library only, no Qt). The Qt app in `code/app/` only shows it.
- Current state and plan: `docs/Загальний план.md`. After each stage: add a dated note in `docs/Розробка/` (what was done, decisions, a "Qt: що нового" section, what was checked) and update the plan and `README.md`. Dated notes are not rewritten.
- Work in stages; after each stage the app builds and all tests pass. Commit and push straight to `main`, no branches or PRs.
- Make 2–3 commits per stage (for example: core with tests, app, notes) and push them. Every commit builds and passes tests.
- Each stage also gets an explanation file `docs/Пояснення/Етап N — <тема>.md` for the owner, who knows C++ but not Qt: walk through every new or changed file (logic and Qt), what each class and method does and why, the Qt concepts used, and likely defense questions. After a stage, stop: the owner reviews the code with the explanation, we discuss it, and only then start the next stage.
- At the end: UML diagrams and the explanatory note (звіт).
- `docs/` is the source of truth; a copy lives in the owner's Obsidian vault `mind` (folder `Argus`). After changing notes, sync it: `rsync -a --exclude .DS_Store --exclude .obsidian docs/ ~/Library/Mobile\ Documents/iCloud~md~obsidian/Documents/mind/Argus/`.
- Checks, from `code/`: `cmake --preset debug && cmake --build --preset debug && ctest --preset debug`.
- Comments in code are few and short: one line, only where the code does not speak for itself (units, a non-obvious algorithm step, why this order). No explanations or tutorials in code — those go into `docs/Пояснення/`.
- Notes and code comments are in Ukrainian; identifiers in English.
