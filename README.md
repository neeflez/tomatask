<h1 align="center">
  <img src="src/icons/tomatask.svg" width="72" alt=""><br>
  Tomatask
</h1>

<p align="center">
  <b>A simple calendar, to-do list and pomodoro timer in one window.</b><br>
  Keyboard-first, offline, no account. Small enough to read, and built for you or your AI agent to reshape.<br>
  Linux, Windows and macOS, and made to feel native on <a href="https://omarchy.org">Omarchy</a>.
</p>

<p align="center">
  <a href="https://github.com/neeflez/tomatask/releases/latest"><img src="https://img.shields.io/github/v/release/neeflez/tomatask?label=download" alt="Latest release"></a>
  <a href="https://github.com/neeflez/tomatask/actions/workflows/build.yml"><img src="https://github.com/neeflez/tomatask/actions/workflows/build.yml/badge.svg" alt="Build"></a>
  <img src="https://img.shields.io/badge/platforms-Linux%20%7C%20Windows%20%7C%20macOS-555" alt="Linux, Windows, macOS">
  <a href="LICENSE"><img src="https://img.shields.io/github/license/neeflez/tomatask" alt="MIT license"></a>
</p>

![Tomatask: a month calendar, today's tasks and a running pomodoro timer](docs/screenshot.png)

## Why Tomatask

Most productivity apps want to be your whole system: projects, tags, sync,
integrations, statistics. Tomatask does three things and stops:

- **Calendar.** A month view. A dot marks a day with open tasks.
- **Tasks.** Type what you need to do and press Enter. It lands on the day you
  picked. Unfinished tasks from earlier days show up under today, so nothing
  slips away.
- **Pomodoro.** 25 minutes of focus, 5 of rest, a long break every fourth
  session. Pick a task with `F` and each finished session is counted on it.

That's it. It opens instantly, works with the keyboard alone, keeps everything
in one plain JSON file on your computer, and never asks you to sign in. Dark or
light, in the accent colour you like.

<p align="center"><img src="docs/light.png" width="70%" alt="Tomatask in light mode with a red accent"></p>

## Make it yours

Tomatask is small on purpose, and built to be changed. About 2,500 lines of
C++ and QML, a test suite, an offscreen screenshot command and an
[`AGENTS.md`](AGENTS.md) map with step-by-step recipes, so a coding agent
(Claude Code, Codex, Cursor, Copilot…) can reshape it for you in minutes.
Fork it, open it in your agent and ask for what you miss:

- *"Add recurring tasks: daily, weekly, on weekdays."*
- *"Add a notes field to tasks and show it when I press Enter."*
- *"Add a week view next to the month."*
- *"Sync my tasks with my CalDAV calendar through a hook."*
- *"Translate it to German."*

Each recipe tells the agent where the change goes, how to keep your data
compatible and how to check the result: `bin/test` and
`tomatask smoke --screenshot out.png`.

You don't even need to touch the code for many things. **Hooks** run your own
scripts when something happens:

```sh
# ~/.config/tomatask/hooks/focus-done  (chmod +x)
#!/bin/sh
echo "$(date -Is) $TOMATASK_TASK_TITLE" >> ~/focus-log.txt
```

Events: `task-added`, `task-done`, `focus-done`, `break-done`; the task comes
in `TOMATASK_TASK_ID`, `TOMATASK_TASK_TITLE` and `TOMATASK_TASK_DATE`.

## Install

| System | How |
| --- | --- |
| **Linux** (any 64-bit distro) | `curl -fsSL https://raw.githubusercontent.com/neeflez/tomatask/main/install.sh \| sh` |
| **Omarchy / Arch** | Build the native package: `git clone https://github.com/neeflez/tomatask && cd tomatask && bin/install` |
| **Windows 10/11** | Download [`Tomatask-setup-x64.exe`](https://github.com/neeflez/tomatask/releases/latest/download/Tomatask-setup-x64.exe) and run it. No admin rights needed. |
| **macOS 12+** (Apple Silicon and Intel) | Download [`Tomatask-macos.dmg`](https://github.com/neeflez/tomatask/releases/latest/download/Tomatask-macos.dmg) and drag Tomatask to Applications. |

The Linux script installs for your user only (no root) and adds Tomatask to your
app launcher. Remove it with `sh install.sh --uninstall`. You can also grab
the [AppImage](https://github.com/neeflez/tomatask/releases/latest/download/Tomatask-x86_64.AppImage)
or a [portable Windows zip](https://github.com/neeflez/tomatask/releases/latest/download/Tomatask-windows-x64.zip).

The builds are not signed yet, so the first launch needs one extra click:
on Windows choose **More info → Run anyway**; on macOS right-click Tomatask,
choose **Open**, or run `xattr -dr com.apple.quarantine /Applications/Tomatask.app`.

## Keyboard

Everything works without the mouse. Press `?` in the app to see this list.

| Key | Action |
| --- | --- |
| `N` or `Ctrl+N` | New task |
| `J` / `K` | Next / previous task |
| `X` | Mark done / not done |
| `E` | Rename |
| `M` | Move to the next day (overdue tasks: to today) |
| `D` | Delete |
| `F` | Work on this task with the timer |
| `Space` | Start / pause the timer |
| `R` / `S` | Reset / skip the timer |
| `←` `→` `↑` `↓` | Previous / next day, week |
| `PgUp` / `PgDn` | Previous / next month |
| `T` | Back to today |
| `Ctrl+Z` / `Ctrl+Shift+Z` | Undo / redo |
| `,` | Settings |
| `Q` | Quit (asks first while the timer runs) |

<p align="center"><img src="docs/shortcuts.png" width="49%" alt="The shortcut overlay"> <img src="docs/settings.png" width="49%" alt="Settings: language, look, the Omarchy bar and the timer"></p>

## On Omarchy

Tomatask is built the way Omarchy's own apps are (Qt Quick, one window, one
job), and it fits in without setup:

- **It follows your theme.** The accent colour and light or dark mode come
  from the current Omarchy theme and change the moment you switch themes.
  Corners follow Hyprland's rounding. Prefer your own colours? Turn off
  *Use the Omarchy theme* in Settings (`,`).
- **It speaks your language.** It uses the language picked in Omarchy's
  Setup > Language, then your system's.
- **It sits in your bar.** Add this to `bar.layout` in
  `~/.config/omarchy/shell.json` (for example in `centerEnd`). It shows how
  many tasks are left today, and the countdown while the timer runs. A click
  opens Tomatask. To hide it again, untick *Show in the Omarchy bar* in
  Settings; no need to edit the file.

```json
{ "id": "tomatask", "type": "command", "exec": "tomatask status", "onClick": "tomatask", "interval": 1 }
```

![The same window in four Omarchy theme accents](docs/themes.png)

## Command line

```sh
tomatask add "Write the report" --date tomorrow   # today, tomorrow, none or YYYY-MM-DD
tomatask list --json                              # today's tasks (--all for everything)
tomatask done <id>
tomatask status                                   # one line of JSON for a status bar
```

Scripts and AI agents can use these to add or read tasks while the window is
open; it picks up the change at once.

## Your data

Tasks live in one JSON file, saved after every change:

| System | File |
| --- | --- |
| Linux | `~/.local/share/tomatask/tasks.json` |
| Windows | `%LOCALAPPDATA%\tomatask\tasks.json` |
| macOS | `~/Library/Application Support/tomatask/tasks.json` |

Settings are in `tomatask.conf` in your config folder (`~/.config/tomatask/` on
Linux). Nothing is ever sent anywhere. The format is documented in
[`AGENTS.md`](AGENTS.md#data), so your own scripts can read it too.

## Similar apps

If Tomatask is too small for you, these do more:
[Super Productivity](https://github.com/johannesjo/super-productivity) (tasks,
time tracking, integrations), [Planify](https://github.com/alainm23/planify)
(GTK to-do list with Todoist and CalDAV sync),
[Pomatez](https://github.com/zidoro/pomatez) and
[Solanum](https://gitlab.gnome.org/World/Solanum) (pomodoro only). Tomatask is
for when you want the calendar, the list and the timer together, and nothing
else.

## Build from source

You need Qt 6.6 or newer (base, declarative, svg) and a C++17 compiler.

```sh
bin/build     # → build/tomatask
bin/test      # backend tests, offscreen
bin/install   # Arch/Omarchy: build and install the package
```

Translations are flat JSON files in [`src/i18n/`](src/i18n), keyed by the
English text. Tomatask speaks English and [Polish](docs/screenshot-pl.png); adding a language is one new
file. Pull requests are welcome.

## License

[MIT](LICENSE) © Miłosz Polinceusz
