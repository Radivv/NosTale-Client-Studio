<p align="center"><img src="docs/images/hero.png" alt="NosTale Client Studio: game-style windows for the NosTale client" width="100%"></p>

<h1 align="center">NosTale Client Studio</h1>

<p align="center"><b>▶ <a href="https://radivv.github.io/NosTale-Client-Studio/">Try the live demo</a></b> - the Widget Studio runs in your browser.</p>

<p align="center"><i>by RG.LAB</i></p>

<p align="center">
A client mod for <b>NosTale 0.9.3.3263</b> private servers: new game-style windows defined in JSON files,<br>
a drag-and-drop <b>Widget Studio</b> to design them, and 40 ready-made features for players and server owners.
</p>

<p align="center">
<a href="LICENSE"><img alt="License: MIT" src="https://img.shields.io/badge/license-MIT-d6aa4c"></a>
<img alt="Platform: Windows x86" src="https://img.shields.io/badge/platform-Windows%20x86-1b2436">
<img alt="Client 0.9.3.3263" src="https://img.shields.io/badge/NosTale%20client-0.9.3.3263-1b2436">
<img alt="C++ 23" src="https://img.shields.io/badge/C%2B%2B-23-1b2436">
<img alt="8 languages" src="https://img.shields.io/badge/languages-8-1b2436">
</p>

---

## What it is

NosTale Client Studio is a DLL that the NosTale client loads by itself at startup (as its splash-screen module `EWSF.EWS`), so it needs **no injector and no third-party loader**. Once in game it:

* builds **windows from JSON files** (`RGWindows\*.json`) that look like native game windows, and **rebuilds them live** a second after you save the file;
* fills those windows with **live data** from packets and game memory (`{gold}`, `{dps}`, `{boss_hp}`, `{top1_name}`… more than 300 placeholders);
* runs **actions** from buttons, sliders, slots and hotkeys: packets to the game or the server, camera, fog, target, walk, try-on, screenshots…
* talks to the server through a small set of **`rg_*` packets**, so a private server can drive achievements, rankings, polls, events, wheels and more without touching the client again.

The **RG Widget Studio** is a single HTML page: drag elements onto a game-style window, see it with sample data, and download the finished JSON file.

<p align="center"><img src="docs/images/studio.png" alt="RG Widget Studio editing the wheel of fortune window" width="100%"></p>

## Features

| For players | For server owners | For presentations |
|---|---|---|
| Session stats with DPS, EXP/h, gold/h and time to level | Achievements and daily tasks counted by the server | Showcase mode with sample data in every window |
| Raid report with damage podium and boss record | Ranking lists, polls and quick votes with live results | Seven ready screenshot scenes (Alt+F1…F7) |
| Loot log, quest helper, bestiary, monster encyclopedia | Event bar with countdown and a weekly event calendar | Screenshot with the server logo (Ctrl+P) |
| Skill keybinds (Alt+1…6) and a quick item bar (Ctrl+1…8) | Login reward calendar, news and loading tips | Cinema mode with camera rotation (Ctrl+K) |
| Buff timers, party window, boss HP warnings | Admin panel with live server stats | Christmas and night themes with snow |
| Fitting room and wardrobe for every costume in the game | Upgrade manager, SP perfection, equipment betting, wheel of fortune | Day/night fog and fog colour from the server |
| Item descriptions on hover, upgrade calculator | Discord Rich Presence with a "Join the server" button | Tutorial with a gold frame around game elements |

Every window is a plain JSON file, so you can restyle, translate or remove any of them, or build new ones in the Studio.

## Screenshots

These images come from the Studio preview, which draws the windows with the same layout and sample data the mod uses in game.

| | | |
|:-:|:-:|:-:|
| <img src="docs/images/windows/achievements.png" width="260" alt="Achievements"><br>Achievements | <img src="docs/images/windows/raid_report.png" width="260" alt="Raid report"><br>Raid report | <img src="docs/images/windows/fitting_room.png" width="260" alt="Fitting room"><br>Fitting room |
| <img src="docs/images/windows/fortune_wheel.png" width="260" alt="Wheel of fortune"><br>Wheel of fortune | <img src="docs/images/windows/poll.png" width="260" alt="Server poll"><br>Server poll | <img src="docs/images/windows/upgrade_manager.png" width="260" alt="Upgrade manager"><br>Upgrade manager |
| <img src="docs/images/windows/settings.png" width="260" alt="Settings"><br>Settings (F10) | <img src="docs/images/windows/stats.png" width="260" alt="Session statistics"><br>Session statistics | <img src="docs/images/windows/login_calendar.png" width="260" alt="Login rewards"><br>Login rewards |
| <img src="docs/images/windows/betting.png" width="260" alt="Equipment betting"><br>Equipment betting | <img src="docs/images/windows/encyclopedia.png" width="260" alt="Monster encyclopedia"><br>Monster encyclopedia | <img src="docs/images/windows/party.png" width="260" alt="Party"><br>Party |

All 27 window previews are in [`docs/images/windows`](docs/images/windows).

## Quick start

1. Download a release (or build it, see below) and copy into the game folder (e.g. `C:\Nostale\`):
   `EWSF.EWS`, `RGMod.ini`, and the folders `RGWindows`, `RGData`, `RGLang`.
   **Back up the original `EWSF.EWS` first**, it is the client's splash module.
2. (Optional) Generate item, monster, quest and map names from your own client files, see [Game names](#game-names).
3. Start the game. Press **F10** for Settings: language, theme, showcase mode, the list of windows and test buttons.

Hotkeys at a glance:

| Keys | Windows |
|---|---|
| F2 … F12 | Controls, Inspector, Raid report, Session stats, Packet viewer, Card upgrade, Session, Showcase, **Settings**, Server demo, Loot log |
| Shift+F1 … F9 | Encyclopedia, Fitting room, Wardrobe, Event calendar, Poll, Upgrade manager, SP perfection, Betting, Wheel of fortune |
| Num 1 … 9 | Quests, Bestiary, Achievements, Skill keys, Item bar, Daily tasks, Ranking, Login rewards, Upgrade calculator |
| Alt+1…6 · Ctrl+1…8 | skills · items from the quick bar |
| Ctrl+K · Ctrl+P · Ctrl+F12 · Alt+F1…F7 | cinema mode · screenshot · admin panel · screenshot scenes |

Any hotkey can be changed in the window's file (`"hotkey"`).

## RG Widget Studio

Open [`docs/studio/index.html`](docs/studio/index.html) in any browser (it works offline). It is also online at <https://radivv.github.io/NosTale-Client-Studio/studio/>.

* 9 element types: label, button, checkbox, slider, dropdown, text field, progress bar, rectangle, item slot; plain or tabbed windows.
* All 40 windows of the mod as templates.
* Live preview with sample data, undo, keyboard nudging, copy / paste / download JSON.
* An action editor with one-click snippets for every action type.

The file format is documented in [docs/WINDOWS-JSON.md](docs/WINDOWS-JSON.md).

A minimal window:

```json
{
  "id": "hello",
  "title": "Hello",
  "x": 120, "y": 120, "w": 260, "h": 120,
  "close": true,
  "hotkey": "F9",
  "widgets": [
    { "type": "label",  "x": 4, "y": 4,  "w": 230, "text": "Gold: {gold}   Level: {level}" },
    { "type": "button", "x": 4, "y": 30, "w": 120, "text": "Say hi",
      "action": { "type": "info", "text": "Hello from NosTale Client Studio!" } }
  ]
}
```

Drop it into `RGWindows\` while the game is running and press F9.

## For server owners

Everything the server decides arrives as `rg_…` packets; clients without the mod simply ignore them.

```
rg_ach_def foxes_100 100 Fox terror|Defeat 100 Foxes|Fox costume
rg_ach foxes_100 37
rg_event invasion 1800 1200 Demon Invasion
rg_poll p1 120 Which event on Saturday?|Double EXP|Demon Invasion|PvP Tournament
rg_rank bosses 1 Radiv 1204
```

* Full list with directions and examples: [docs/SERVER-PACKETS.md](docs/SERVER-PACKETS.md)
* Achievements walkthrough with a C# emulator sketch: [docs/SERVER-ACHIEVEMENTS.md](docs/SERVER-ACHIEVEMENTS.md)
* Discord status: [docs/DISCORD.md](docs/DISCORD.md)

Rewards, rolls and permissions are always decided **on the server**; the client only displays them, so a tampered client gains nothing.
Every window has a **Test** tab that fakes the server replies, so the look can be checked before the server side exists.

A multilingual user guide for players and owners (English, Polski, Deutsch, Français, Español, Italiano) is in [`docs/site/index.html`](docs/site/index.html).

<p align="center"><img src="docs/images/guide.png" alt="Multilingual user guide with the hotkey map" width="85%"></p>

## Building

Requirements: Windows, Visual Studio 2022 (MSVC, C++ desktop workload), CMake 3.20+. The DLL must be **32-bit**.

```bat
cmake -S . -B build -A Win32
cmake --build build --config Release
```

The output is `build\Release\EWSF.EWS`. GitHub Actions ([`.github/workflows/build.yml`](.github/workflows/build.yml)) builds every push, packs `dist/` with the example files and attaches them to releases for `v*` tags.

### Game names

Names of items, monsters, quests, skills, maps and costumes are Gameforge content, so they are **not in this repository**. Generate them from your own client:

```bat
python tools\data\nosx.py C:\Nostale\NostaleData\NSgtdData.NOS gtd
python tools\data\nosx.py C:\Nostale\NostaleData\NSlangData_UK.NOS lang
python tools\data\make_rgdata.py gtd lang C:\Nostale\RGData uk
```

Other languages go into `RGData\<code>\` (e.g. `make_rgdata.py gtd lang_pl C:\Nostale\RGData\pl pl`). Without these files the windows still work and show item numbers instead of names.

## Project layout

```
src/
  loader/     DLL entry, game memory manager bridge, crash diagnostics
  core/       packet hooks, fog, server/channel (from NosTaleSDK, fixed for 3263)
  game/       game function calls: camera, target, walk, talk
  windows/    JSON window loader, actions, placeholders, per-character layout
  features/   Tracker, Collection, Extras, Looks, Workshop, Lang, Discord
  demo/       built-in RG.LAB Demo window and shared helpers
examples/
  RGWindows/  40 window files      RGData/  data and sample files      RGLang/  translations
docs/
  studio/     RG Widget Studio     site/    user guide     images/  screenshots
  WINDOWS-JSON.md  SERVER-PACKETS.md  SERVER-ACHIEVEMENTS.md  DISCORD.md  CLIENT-3263.md  FIXES.md
tools/
  data/       .NOS unpacker and name table generator      site/  guide generator
third_party/  NosSDK, WidgetKit, nlohmann/json (MIT)
```

## Languages

English is built in. `RGLang` holds Polski, Deutsch, Français, Español, Italiano, Čeština and Türkçe; each file maps the English text to its translation, placeholders included. Switch in Settings (F10) without restarting; the choice is saved per character. To add a language, copy `de.json`, translate the values and pick it in Settings.

## Status

* Tested in game on client 0.9.3.3263 (December 2026): startup, JSON windows with hot reload, all control types, live data, item drag and drop, packets, fog, clean exit.
* Features added after that (0.3 – 0.9) build cleanly in CI and are checked in the Studio preview, but are **not yet verified in game**. Packet formats for `u_s`, `u_i`, `bf`, `qstlist`, `pinit` and the `eq` look list follow OpenNos and may need adjusting for other clients or emulators.
* Only the 0.9.3.3263 client is supported. Memory offsets are found by pattern, but class layouts are version-specific, see [docs/CLIENT-3263.md](docs/CLIENT-3263.md).

## Credits

This project stands on the work of these open-source authors. Thank you!

| Project | Author | What it gave this project | Licence |
|---|---|---|---|
| [NosTaleSDK](https://github.com/ApourtArtt/NosTaleSDK/tree/V1) (`V1` branch, ClientModding) | ApourtArtt | packet send/receive hooks, fog and server/channel managers; fixed for client 3263 (see [docs/FIXES.md](docs/FIXES.md)) | MIT (licence file of the `V1` branch), [`third_party/LICENSE-NosTaleSDK-ApourtArtt`](third_party/LICENSE-NosTaleSDK-ApourtArtt) |
| [NosSDK](https://github.com/bazizyon/NosSDK_-NosBoost-) | bazizyon | up-to-date layouts of the game's window and object classes (only `classes/TList.h` changed) | MIT, [`third_party/nossdk/LICENSE`](third_party/nossdk/LICENSE) |
| [NosBoost-ModKit](https://github.com/bazizyon/NosBoost-ModKit) (WidgetKit) | bazizyon | slider, dropdown, text field and tabbed window controls (unchanged) | MIT, [`third_party/widgetkit/LICENSE`](third_party/widgetkit/LICENSE) |
| [NosBoost-ControllerSupport](https://github.com/bazizyon/NosBoost-ControllerSupport) | bazizyon | patterns and calling conventions for camera, targeting, walking, stop and NPC talk (rewritten in `src/game/GameApi.cpp`) | MIT, [`third_party/LICENSE-ControllerSupport-bazizyon`](third_party/LICENSE-ControllerSupport-bazizyon) |
| [nlohmann/json](https://github.com/nlohmann/json) 3.11.3 | Niels Lohmann | JSON parsing (unchanged) | MIT, [`third_party/nlohmann/LICENSE.MIT`](third_party/nlohmann/LICENSE.MIT) |
| [OpenNos](https://github.com/OpenNos/OpenNos) | OpenNos contributors | reference only: packet formats and the sample upgrade chances in `RGData/upgrades.json`; no code copied | GPL-2.0 (no code used, so it does not apply here) |

Also: the NosTale modding community, whose public notes on the client and its `.NOS` archive format made the data tools possible, and the Discord developer documentation for the Rich Presence IPC protocol.

## Disclaimer

This is an unofficial fan project. It is **not affiliated with, endorsed or sponsored by Gameforge or Entwell**. NosTale is a trademark of its respective owners. The repository contains no game files, art or text; game names are generated locally from a client you already have.
Modifying the game client may break the terms of service of official servers. Use this project only on private servers whose owners allow it, and at your own risk.

## Licence

[MIT](LICENSE) © 2026 RG.LAB. Third-party code keeps its own MIT licences listed above. Only the `V1` branch of NosTaleSDK was used: it carries an MIT licence; the newer default branch of that repository has no licence file, so no code was taken from it.
