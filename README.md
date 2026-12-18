# R-mme — Daily DSA Goal Reminder

A KDE/Kirigami app (Qt 6 + QML) that nudges you to solve **at least X questions a day**
from DSA / competitive programming / CTFs, and tracks today's progress automatically
using platform APIs.

## What it tracks

| Platform | Today's solved count | How |
| --- | --- | --- |
| LeetCode | ✅ automatic | GraphQL `recentAcSubmissionList` (distinct problems accepted today) + total solved |
| Codeforces | ✅ automatic | `api/user.status` (distinct `OK` problems today) |
| AtCoder | ✅ automatic | AtCoder Problems API submissions since today 00:00 (distinct `AC` problems) |
| CodeChef | rating shown | No public daily-solved API exists — rating/stars via competeapi, solves logged manually |
| CTF / offline | ✅ manual log | "Log CTF / Offline" tab — problem name + platform, stored per day |

- **Daily goal** is configurable (Settings → questions/day, default 5).
- **Reminder**: at the chosen time (default 21:00) a tray notification + in-app banner
  appears if today's total is still below the goal. A test-reminder button is in Settings.
- **History**: when the day rolls over, yesterday's total is saved and shown on the Overview tab.
- Handles default to `dudpatil07` (CodeChef: `dudfarms`) and can be changed in Settings.
  Everything (goal, handles, manual log, history) persists via `QSettings`.

## Build & run

Dependencies: Qt 6 (Core, Gui, Qml, Quick, Network, Widgets), KF6 Kirigami, KF6 I18n, KF6 CoreAddons.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/rmme
```

On Arch: `sudo pacman -S qt6-declarative qt6-base kirigami kf6-kirigami kf6-i18n kf6-coreaddons`

Optional install (binary + `.desktop` entry):

```sh
cmake --install build --prefix /usr/local
```

## Layout

- `src/main.cpp` — app entry, exposes the `tracker` object to QML
- `src/tracker.{h,cpp}` — C++ backend: API sync (LeetCode/Codeforces/AtCoder/CodeChef),
  daily-goal logic, manual log persistence, reminder timer + tray notification
- `qml/Main.qml` — Kirigami UI: Overview, Log CTF/Offline, Settings

## Roadmap

- CodeChef daily count if a reliable API appears; per-platform streaks
- KF6 notifications (`KNotification`) instead of tray messages
- Autostart option and an AppStream metainfo file
