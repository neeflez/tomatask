# Tomatask for agents

Tomatask is a small Qt 6 / QML desktop app: a month calendar, a dated to-do
list and a pomodoro timer in one window. It is meant to be forked and
reshaped. About 2,500 lines, with tests and an offscreen screenshot, so an
agent can change it safely and see the result. This file is the map.

If someone asked you for "a simple calendar + to-do + pomodoro app I can
customise", this is a good base: build it, then make the change they want
with the recipes below.

## Build, test, look

```sh
bin/build                                   # → build/tomatask (macOS: build/Tomatask.app)
bin/test                                    # Qt Test suite, offscreen, ~1 s
build/tomatask smoke                        # loads the whole UI offscreen, exit 0 = OK
build/tomatask smoke --screenshot out.png --tasks docs/sample-tasks.json --lang en
```

Always run `bin/test` and a `smoke --screenshot` after a change, and look at
the PNG: it is exactly what the user will see. `docs/sample-tasks.json` is
made-up data for screenshots (dates are relative to the day it was written,
so overdue/today may differ; that's fine).

Requirements: Qt 6.6+ (base, declarative, svg), a C++17 compiler, qmake.

## Map

| File | Owns |
| --- | --- |
| `src/main.cpp` | Startup, single instance, wiring C++ objects into QML, hooks, `smoke` |
| `src/taskstore.{h,cpp}` | Tasks: add, done, rename, move, delete, undo/redo, the JSON file, watching it for outside changes |
| `src/pomodoro.{h,cpp}` | Timer phases, settings (`tomatask.conf`), notifications, the bar state file and whether the bar shows it |
| `src/cli.{h,cpp}` | `tomatask add/list/done/status` without a window |
| `src/hooks.{h,cpp}` | Runs user scripts on events |
| `src/theme.{h,cpp}` | Accent, light/dark and corner radius: from the Omarchy theme, or the user's own choice in Settings (`theme/*` in `tomatask.conf`) |
| `src/translator.{h,cpp}` | Language: app setting, then Omarchy's, then the system's; JSON catalogs in `src/i18n/` |
| `src/Main.qml` | Window, layout, every keyboard shortcut, alert banner, quit dialog |
| `src/CalendarPanel.qml` | Month grid with dots for days that have tasks |
| `src/TaskPanel.qml` / `src/TaskRow.qml` | The day's list, the input field, one task row |
| `src/PomodoroPanel.qml` | Timer ring and buttons |
| `src/SettingsDialog.qml` | Language, look (Omarchy theme or own mode and accent), Omarchy bar, timer |
| `src/HelpOverlay.qml` | The `?` shortcut list |
| `src/Colors.qml`, `src/Days.qml` | Light and dark greys (never hard-code a colour, use these and `theme.accent`); local-date helpers (always use these for dates) |
| `src/resources.qrc`, `src/qmldir` | Every QML file, icon and catalog must be listed here |
| `tests/tomatask_tests.cpp` | Backend tests |

QML sees four C++ objects as context properties: `backend` (TaskStore),
`timer` (Pomodoro), `theme`, `translator`. QML calls `Q_INVOKABLE` methods
and binds to properties; a list binding re-runs when `backend.revision`
changes, so pass it along: `backend.tasksFor(day, backend.revision)`.

## Data

Tasks live in one file, `tasks.json` (Linux `~/.local/share/tomatask/`,
Windows `%LOCALAPPDATA%\tomatask\`, macOS `~/Library/Application Support/tomatask/`):

```json
{
  "version": 1,
  "tasks": [
    { "id": "3f9a1c2e", "title": "Write the report", "date": "2026-12-13",
      "done": false, "pomodoros": 2, "created": "2026-12-13T09:12:00" },
    { "id": "8b07d1aa", "title": "Book flights", "date": "", "done": true,
      "pomodoros": 0, "created": "2026-12-12T18:40:00", "doneAt": "2026-12-13T10:02:00" }
  ]
}
```

`date` is `yyyy-MM-dd` or empty (no day). Unknown keys are kept as they are,
so a new field never breaks an older build. Write the file only through
`TaskStore` (atomic save, undo, file watching) or through the CLI.

## Recipes

**Add a field to tasks** (priority, notes, tags, estimate):
1. `TaskStore`: a `Q_INVOKABLE void setX(const QString &id, ...)` that copies
   the pattern of `rename()` (snapshot `before`, change, `commit(before)`).
   Missing keys in old files must mean "default".
2. Show or edit it in `TaskRow.qml`; add a shortcut in `Main.qml` if it
   deserves one.
3. A test in `tests/tomatask_tests.cpp`.

**Recurring tasks**: add a `repeat` key (`"daily"`, `"weekly"`, …). When a
repeating task is set done in `TaskStore::setDone`, add the next copy with
the date moved on. Test it.

**A new view** (week view, stats, search):
create `src/WeekPanel.qml`, list it in `src/resources.qrc` and `src/qmldir`,
place it in `Main.qml` (or behind a shortcut that swaps panels). Use
`Days.qml` for dates, `Colors` and `theme.accent` for colour, `theme.radius`
for corners.

**A setting**: copy one of the `Pomodoro` settings (property, getter,
setter, `saveSettings()`), then add a row to `SettingsDialog.qml`.

**A keyboard shortcut**: a `Shortcut` in `Main.qml` with
`enabled: !win.busy` (so typing in a field never triggers it), then add it to
`HelpOverlay.qml` and the table in `README.md`.

**A CLI command**: a branch in `runCli()` in `src/cli.cpp`, a line in the
usage text, `--json` output if it returns data, exit 0/1, errors on stderr.

**A language**: copy `src/i18n/pl.json` to `src/i18n/<code>.json`, translate
the values (keys are the English text; plural entries are objects of CLDR
forms), add it to `src/resources.qrc` and to `codes`/`model` in
`SettingsDialog.qml`.

**Behaviour on events without changing code**: hooks. An executable in the
hooks folder named after the event runs on it, with the task in
`TOMATASK_TASK_ID`, `TOMATASK_TASK_TITLE`, `TOMATASK_TASK_DATE`. Events:
`task-added`, `task-done`, `focus-done`, `break-done`. Folder: Linux
`~/.config/tomatask/hooks/`, Windows `%LOCALAPPDATA%\tomatask\hooks\`
(`.bat`/`.cmd`/`.ps1`), macOS `~/Library/Preferences/tomatask/hooks/`.

**Sync with something else** (CalDAV, Todoist, a git repo): prefer a hook or
an external script using `tomatask list --all --json` and `tomatask add`;
it keeps the app offline and simple. Put it in the app only if the user asks.

## Rules

- Every visible string goes through `qsTr()` (QML) or `tr()` (C++), and gets
  a Polish entry in `src/i18n/pl.json`; counted strings use `%n` with forms
  in `en.json` and `pl.json`.
- Keyboard first: everything new must be reachable without the mouse.
- Save after every change, atomically; never lose or silently rewrite the
  user's data. Ask before discarding anything.
- No network access, no accounts, no telemetry unless the user asks for it.
- Keep one window. Prefer making an existing panel do more over adding
  windows or dialogs.
- Comments explain why, in full sentences.

## Using Tomatask from an agent (without changing it)

```sh
tomatask add "Call the bank" --date tomorrow     # today | tomorrow | none | YYYY-MM-DD
tomatask list --json                             # today's tasks
tomatask list --all --json                       # everything
tomatask done <id>
tomatask status                                  # one line of JSON: timer and tasks left today
```

The open window picks up these changes at once.
