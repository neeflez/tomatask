<h1 align="center">
  <img src="src/icons/planer.svg" width="72" alt=""><br>
  Planer
</h1>

<p align="center">
  <b>A simple calendar, to-do list and pomodoro timer in one window.</b><br>
  Keyboard-first, offline, no account. Linux, Windows and macOS, and made to feel native on <a href="https://omarchy.org">Omarchy</a>.
</p>

<p align="center">
  <a href="https://github.com/neeflez/planer/releases/latest"><img src="https://img.shields.io/github/v/release/neeflez/planer?label=download" alt="Latest release"></a>
  <a href="https://github.com/neeflez/planer/actions/workflows/build.yml"><img src="https://github.com/neeflez/planer/actions/workflows/build.yml/badge.svg" alt="Build"></a>
  <img src="https://img.shields.io/badge/platforms-Linux%20%7C%20Windows%20%7C%20macOS-555" alt="Linux, Windows, macOS">
  <a href="LICENSE"><img src="https://img.shields.io/github/license/neeflez/planer" alt="MIT license"></a>
</p>

![Planer: a month calendar, today's tasks and a running pomodoro timer](docs/screenshot.png)

## Why Planer

Most productivity apps want to be your whole system: projects, tags, sync,
integrations, statistics. Planer does three things and stops:

- **Calendar.** A month view. A dot marks a day with open tasks.
- **Tasks.** Type what you need to do and press Enter. It lands on the day you
  picked. Unfinished tasks from earlier days show up under today, so nothing
  slips away.
- **Pomodoro.** 25 minutes of focus, 5 of rest, a long break every fourth
  session. Pick a task with `F` and each finished session is counted on it.

That's it. It opens instantly, works with the keyboard alone, keeps everything
in one plain JSON file on your computer, and never asks you to sign in.

## Install

| System | How |
| --- | --- |
| **Linux** (any 64-bit distro) | `curl -fsSL https://raw.githubusercontent.com/neeflez/planer/main/install.sh \| sh` |
| **Omarchy / Arch** | Build the native package: `git clone https://github.com/neeflez/planer && cd planer && bin/install` |
| **Windows 10/11** | Download [`Planer-setup-x64.exe`](https://github.com/neeflez/planer/releases/latest/download/Planer-setup-x64.exe) and run it. No admin rights needed. |
| **macOS 12+** (Apple Silicon and Intel) | Download [`Planer-macos.dmg`](https://github.com/neeflez/planer/releases/latest/download/Planer-macos.dmg) and drag Planer to Applications. |

The Linux script installs for your user only (no root) and adds Planer to your
app launcher. Remove it with `sh install.sh --uninstall`. You can also grab
the [AppImage](https://github.com/neeflez/planer/releases/latest/download/Planer-x86_64.AppImage)
or a [portable Windows zip](https://github.com/neeflez/planer/releases/latest/download/Planer-windows-x64.zip).

The builds are not signed yet, so the first launch needs one extra click:
on Windows choose **More info → Run anyway**; on macOS right-click Planer,
choose **Open**, or run `xattr -dr com.apple.quarantine /Applications/Planer.app`.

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

<p align="center"><img src="docs/shortcuts.png" width="49%" alt="The shortcut overlay"> <img src="docs/settings.png" width="49%" alt="Settings: language and timer lengths"></p>

## On Omarchy

Planer is built the way Omarchy's own apps are (Qt Quick, one window, one
job), and it fits in without setup:

- **It follows your theme.** The accent colour comes from the current Omarchy
  theme and changes the moment you switch themes. Corners follow Hyprland's
  rounding.
- **It speaks your language.** It uses the language picked in Omarchy's
  Setup > Language, then your system's.
- **It sits in your bar.** Add this to `bar.layout` in
  `~/.config/omarchy/shell.json` (for example in `centerEnd`). It shows how
  many tasks are left today, and the countdown while the timer runs. A click
  opens Planer.

```json
{ "id": "planer", "type": "command", "exec": "planer status", "onClick": "planer", "interval": 1 }
```

![The same window in four Omarchy theme accents](docs/themes.png)

## Command line

```sh
planer add "Write the report" --date tomorrow   # today, tomorrow, none or YYYY-MM-DD
planer list --json                              # today's tasks
planer done <id>
planer status                                   # one line of JSON for a status bar
```

Scripts and AI agents can use these to add or read tasks while the window is
open; it picks up the change at once.

## Your data

Tasks live in one JSON file, saved after every change:

| System | File |
| --- | --- |
| Linux | `~/.local/share/planer/tasks.json` |
| Windows | `%LOCALAPPDATA%\planer\tasks.json` |
| macOS | `~/Library/Application Support/planer/tasks.json` |

Settings are in `planer.conf` in your config folder (`~/.config/planer/` on
Linux). Nothing is ever sent anywhere.

## Similar apps

If Planer is too small for you, these do more:
[Super Productivity](https://github.com/johannesjo/super-productivity) (tasks,
time tracking, integrations), [Planify](https://github.com/alainm23/planify)
(GTK to-do list with Todoist and CalDAV sync),
[Pomatez](https://github.com/zidoro/pomatez) and
[Solanum](https://gitlab.gnome.org/World/Solanum) (pomodoro only). Planer is
for when you want the calendar, the list and the timer together, and nothing
else.

## Build from source

You need Qt 6.6 or newer (base, declarative, svg) and a C++17 compiler.

```sh
bin/build     # → build/planer
bin/test      # backend tests, offscreen
bin/install   # Arch/Omarchy: build and install the package
```

Translations are flat JSON files in [`src/i18n/`](src/i18n), keyed by the
English text. Planer speaks English and [Polish](docs/screenshot-pl.png); adding a language is one new
file. Pull requests are welcome.

## License

[MIT](LICENSE) © Miłosz Polinceusz
