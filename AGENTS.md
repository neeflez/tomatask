# Working on Planer

Planer is a Qt 6 / QML desktop app: a month calendar, a to-do list and a
pomodoro timer. C++ owns state and files (`src/taskstore.*`, `src/pomodoro.*`),
QML owns layout and keys (`src/*.qml`). Keep it small: one window, three jobs.

- Build: `bin/build` (qmake + make, output `build/planer`).
- Test: `bin/test` runs the Qt Test suite offscreen. Add a test for any
  backend change.
- Smoke: `build/planer smoke` loads the whole window offscreen and exits 0.
- Every visible string goes through `qsTr()` / `tr()`; add the Polish text to
  `src/i18n/pl.json`, and plural forms to `src/i18n/en.json`.
- New QML files and icons must be listed in `src/resources.qrc` (and QML
  types in `src/qmldir`).
- Data is saved atomically after every change; never write the tasks file
  any other way.

To use Planer from an agent rather than change it, use the command line:
`planer add "<text>" --date today|tomorrow|YYYY-MM-DD`, `planer list --json`,
`planer done <id>`.
