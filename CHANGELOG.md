# Changelog

## 1.0.0 – English edition (18 December 2026)

- English is now the built-in language: window files, data files, Studio, documentation, code comments and logs.
- Polish moved to `RGLang/pl.json` like every other translation; all 8 languages are kept (en, pl, de, fr, es, it, cz, tr).
- File and window names in English: `RGWindows/achievements.json`, `RGData/events.json`, `RGCharacters.ini`, `Screenshots/` and so on (full list in the README).
- RG Widget Studio: all 40 windows as templates, download works outside claude.ai (plain file download), English sample data.
- Multilingual user guide moved to `docs/site/index.html`, built by `tools/site/build.py`.

## 0.9.0

- Discord status: level, map, play time, logo and a server button (settings in `RGMod.ini [discord]`, see `docs/DISCORD.md`).
- Party window: members' HP and MP bars, "down!" on death; shows itself.
- Wheel of fortune (Shift+F9): once a day, animation, fields and result from the server (showcase only without a server).
- Tutorial: steps with a blinking gold frame around game elements and mod windows; starts by itself for new characters.
- Map names from the game (`{map_name}`) in 8 languages.
- Window texts in 8 languages: Polish, English, German, French, Spanish, Italian, Czech, Turkish.

## 0.8.0

- Showcase mode (F10 → Showcase): every window filled with sample data from `RGData\demo.json`, for screenshots and presentations.
- Ready-made scenes (Alt+F1…F7): combat, looks, server life, upgrading, character, admin panel, Christmas. Each opens a set of windows laid out on screen (`RGData\scenes.json`).
- In showcase mode the character's window layout is not overwritten; turning it off restores the previous one.

## 0.7.0

- Upgrade manager (Shift+F6): up to 5 items at once, target level, average cost, attempt log.
- SP card perfection (Shift+F7): attack, defence, element and HP bars, chance, stones.
- Equipment betting (Shift+F8): a roll wheel with a slowing animation; the server can set the fields.
- Placeholders with several parameters: `{upm_cost@u1@goal}`.
- A slot also remembers its inventory position (`{var:u1_slot}`), data `{inv_upgrade@…}`, `{inv_rare@…}`, `{inv_slot@…}`.

## 0.6.0

- Fitting room (Shift+F2): any wings, suit, costume hat, weapon skin, mask and hat from the game on your character (only on your screen).
- Wardrobe (Shift+F3): costumes and wings from the inventory; try them on or wear them.
- Cinema mode (Ctrl+K): slow camera rotation, also without the interface.
- Fog by time of day (dawn, sunset, night) and fog colour from the server.
- Window themes: Christmas with falling snow, and night.
- Screenshot with the server logo and name (Ctrl+P), saved into the Screenshots folder.
- Polls and quick votes with live results (rg_poll packets).
- Monster encyclopedia (Shift+F1): level, drops from the game files, how many you defeated.
- Experience calculator in the stats window: EXP and time left to the next level.
- Weekly event calendar (Shift+F4).
- Custom item descriptions next to the mouse (example: archer arrows).
- Names from the game in 8 languages (RGData\<language>).

## 0.5.0

- Languages via `RGLang` files, switched in Settings without a restart.
- Settings window (F10): language, showing and hiding windows, test buttons.
- Every character remembers its windows, keys and language.
- Skill keybinds (Num 4): Alt+1…6 casts the chosen skills on the target.
- Quick item bar (Num 5): drag an item from the inventory, Ctrl+1…8 uses it.
- Buff window with the time left for each buff (shows itself).
- Event bar at the top centre with a countdown; schedule from `events.json` or from the server; simulation in Settings.
- Toasts in the top-right corner: achievements, rare drops, raid records, events.
- Boss warnings at 50, 25 and 10% HP (text in the centre and a sound).
- Daily tasks (Num 6): local with a midnight reset or from the server.
- Server ranking (Num 7), login rewards (Num 8), upgrade calculator (Num 9).
- A tip on map change and server news.
- Admin panel (Ctrl+F12, admins only) with server stats.
- Skill and effect names from the game files.
- Full packet list: `docs/SERVER-PACKETS.md`.

## 0.4.0

- Names from the game files: 6964 items with prices, 2684 monsters and 3274 quests (`RGData`).
- Loot log (F12): what you picked up, how many, NPC value, most common items.
- Quest helper (Num 1): active quests with names and progress bars.
- Bestiary (Num 2): monsters killed per species, saved between sessions.
- Achievements (Num 3): 20 editable examples in `achievements.json` and a gold window on unlock.
- Server achievements: `rg_ach_def`, `rg_ach`, `rg_ach_done`, `rg_ach_clear` packets and the `rg_ach_req` request.
- Windows: `hideAfter` field (the window hides itself).

## 0.3.0 (8 December 2026)

- Stats from packets: damage, DPS, crits, monsters killed, EXP and gold per hour.
- Raid report: time, boss record (`RGStats.ini`), damage podium, strongest hit, your score; shows itself after a boss dies.
- Objects on the map: monsters, players, NPCs, items, nearest monster.
- Live packet viewer with filter and pause.
- Game window inspector: class and position of the element under the mouse.
- Game functions (patterns from NosBoost-ControllerSupport, verified on 3263): camera, target nearest monster, talk to NPC, walk to tile, stop.
- JSON windows: `onPacket` (server replies), `onEvent`, `showOn`, actions `show`/`hide`/`toggle`, `reset`, `filter`, `pause`, `camera`, `target`, `talk`, `walk`, `stop`; `set`/`add` with placeholders.
- New windows: stats, raid report, packets, controls, inspector, server demo. The Studio has them as templates.

## 0.2.1 (8 December 2026)

- Fixed a crash on game exit: NosSDK's window element list had a wrong type pointer and a buffer outside game memory (docs/FIXES.md, item 16).
- A counter that was never touched shows 0 instead of nothing.
- Confirmed in game on 8 December: three windows loaded from `RGWindows`, controls, live data.

## 0.2.0 (8 December 2026)

- Windows from JSON files in the `RGWindows` folder, rebuilt live after a file change.
- 9 element types: label, button, checkbox, slider, dropdown, text field, progress bar, rectangle, item slot; plain or tabbed windows.
- Live data in texts and bars (`{gold}`, `{level}`, `{var:…}` and more).
- Actions: message, packet to the game, packet to the server, fog, counters, random rolls, conditions, tabs, closing.
- Hotkey to show a window (`hotkey`).
- RG Widget Studio: browser window editor with a game-style preview and file export.
- Examples: `showcase.json`, `upgrade.json`, `session.json`.
- The built-in demo window is off by default.

## 0.1.0 (8 December 2026)

First version.

- Own mod startup through `EWSF.EWS`, without NosBoost and without an injector.
- RG.LAB Demo window: controls, upgrading (simulation), live packets, world.
- Dragging items from the inventory into your own window.
- Mod memory from the game's memory manager (fixes the crash on exit).
- 15 fixes compared to NosTaleSDK V1, see [docs/FIXES.md](docs/FIXES.md).

Confirmed in game on 7 December 2026 on a private server: window and tabs, text field, in-game messages, item drag and drop, on-screen gold swap, fog colour.
