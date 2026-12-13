# Planer

Kalendarz, lista zadań i pomodoro w jednym oknie, zrobione jak aplikacje
Omarchy: Qt Quick, sterowanie z klawiatury, kolor akcentu z aktualnego motywu.

![Planer](docs/screenshot.png)

- **Kalendarz**: miesiąc po lewej; kropka oznacza dzień z otwartymi zadaniami,
  pusta kropka dzień, w którym wszystko jest zrobione.
- **Zadania**: wpisujesz i naciskasz Enter, zadanie trafia na wybrany dzień.
  Na dziś widać też niezrobione zadania z poprzednich dni („Zaległe”).
- **Pomodoro**: 25 min skupienia, 5 min przerwy, 15 min długiej przerwy co
  4 sesje (do zmiany w ustawieniach). Ukończona sesja dopisuje się do zadania,
  nad którym pracujesz. Na koniec sesji przychodzi powiadomienie; dźwięk jest
  domyślnie wyłączony.

Zadania są w `~/.local/share/planer/tasks.json`, ustawienia w
`~/.config/planer/planer.conf`. Wszystko zapisuje się od razu.

## Skróty

| Klawisz | Co robi |
| --- | --- |
| `N`, `/`, `Ctrl+N` | Nowe zadanie |
| `Enter` | Dodaj zadanie (podczas pisania) |
| `Esc` | Wyjdź z pola tekstowego |
| `J` / `K` | Następne / poprzednie zadanie |
| `X` | Zrobione / niezrobione |
| `E`, `F2` | Zmień nazwę |
| `M` | Przenieś na następny dzień (zaległe: na dziś) |
| `D`, `Delete` | Usuń |
| `F` | Pracuj nad zadaniem z timerem |
| `Ctrl+Z` / `Ctrl+Shift+Z` | Cofnij / ponów |
| `←` `→` / `↑` `↓` | Poprzedni / następny dzień / tydzień |
| `PgUp` / `PgDn` | Poprzedni / następny miesiąc |
| `T`, `Home` | Dziś |
| `Space` | Start / pauza timera |
| `R` / `S` | Timer od nowa / pomiń fazę |
| `,` | Ustawienia timera |
| `?` | Wszystkie skróty |
| `Q` | Zamknij (pyta, gdy timer działa) |

## Z terminala

```sh
planer add "Napisać raport" --date jutro   # today, tomorrow, none, rrrr-MM-dd
planer list --json
planer done <id>
planer status                              # JSON dla paska Omarchy
```

`planer status` wypisuje jedną linię w formacie widżetu `type: "command"`:
odliczanie z ikoną, gdy timer działa, a poza tym liczbę zadań na dziś.

## Język

Planer idzie za językiem wybranym w Omarchy (Setup > Language). Gdy żaden nie
jest wybrany, mówi po polsku.

## Budowanie

```sh
bin/build     # build/planer
bin/test      # testy offscreen
bin/install   # paczka Arch, potem Planer jest w menu aplikacji
```
