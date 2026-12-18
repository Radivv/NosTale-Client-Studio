# Windows from JSON files

The mod loads every `*.json` file from the `RGWindows` folder inside the game folder (e.g. `C:\Nostale\RGWindows\`).
The folder is checked every second: a new or changed file builds its window right away, a deleted file hides it. No game restart needed.
The easiest way to make them is **RG Widget Studio** (`tools/studio/index.html`). Ready-made examples live in `examples/RGWindows`.

Contents: [Window](#window) · [Elements](#elements) · [Live data](#live-data) · [Actions](#actions) · [Server replies](#server-replies-onpacket) · [Events](#events) · [Translations](#translations) · [Troubleshooting](#troubleshooting)

## Window

```json
{
  "id": "my_window",
  "title": "My window",
  "x": 120, "y": 120, "w": 300, "h": 200,
  "close": true,
  "hotkey": "F9",
  "widgets": [ ... ]
}
```

| Field | Meaning |
|---|---|
| `id` | window name, usually the same as the file name |
| `title` | text on the title bar |
| `x`, `y` | position on the game screen |
| `w`, `h` | window size |
| `close` | close button (×) |
| `hotkey` | shows / hides the window: `F1`…`F12`, `NUM0`…`NUM9`, also with modifiers: `"ALT+1"`, `"CTRL+F12"`, `"SHIFT+Q"` |
| `visible` | `false` = the window starts hidden (open it with its hotkey) |
| `showOn` | event that shows the window by itself, e.g. `"raid_end"`; see [Events](#events) |
| `hideAfter` | milliseconds; a window shown by `showOn` hides itself after this time (e.g. `6000`) |
| `onPacket` | reactions to server packets, see [Server replies](#server-replies-onpacket) |
| `onEvent` | actions on an event: `[{ "event": "raid_end", "action": ... }]` |
| `binds` | `[{"key":"ALT+1","action":{…}}]`, works even while the window is closed (when the game has focus) |
| `anchor` | `top`, `center`, `bottom` (centred horizontally; `y` = margin), `topright`, `bottomright` (`x` = margin from the right), `mouse` (follows the cursor) |
| `autoVisible` | placeholder, e.g. `"{event_visible}"`; `0` or empty hides the window, anything else shows it |
| `autoSend` | `{"packet":"rg_srv_req","every":30000}`: sent when the window opens and every `every` ms |
| `requires` | `"admin"`: the window exists only after the server sends `rg_admin 1` (or with `admin=1` in RGMod.ini) |
| `saveVars` | variables saved per character, e.g. `["s1","q1"]` |
| `remember` | `false`: do not remember whether the window was open |
| `widgets` | elements of a window without tabs |
| `pages` | instead of `widgets`: tabs `[{ "title": "...", "widgets": [...] }]` |

Element positions (`x`, `y`) count from the top-left corner of the window's client area, i.e. 12 px from the left and 40 px from the top of the frame.
Window positions, visibility and the language are saved per character in `RGCharacters.ini`.

## Elements

| `type` | Fields | Notes |
|---|---|---|
| `label` | `text`, `w` | the text may contain live data, e.g. `{gold}` |
| `button` | `text`, `w`, `action` | fixed height 17 px; a `{placeholder}` in the text updates live, an empty text hides the button |
| `checkbox` | `text`, `w`, `var`, `checked`, `action` | `{var:name}` gives 1 or 0 |
| `slider` | `w`, `var`, `min`, `max`, `step`, `value`, `suffix`, `action` | shows its value on the right |
| `dropdown` | `text` (when nothing is chosen), `w`, `var`, `items`, `rows`, `source`, `action` | `{var:name}` gives the chosen index |
| `edit` | `w`, `h`, `var`, `text` (starting text) | `{var:name}` gives the typed text |
| `progress` | `w`, `h`, `value`, `max`, `color`, `back` | `value` is a number or a placeholder, e.g. `"{var:power}"` |
| `rect` | `w`, `h`, `color`, `alpha` | colour `#RRGGBB` |
| `slot` | `color`, `var`, `onDrop` | 44×44 px; drag an item or a skill here. With `var` the variable gets the item number (vnum), used by `{item_name@q1}` and the `useitem` action |

`dropdown` with `"source"` fills itself: `wings`, `suit`, `chat` (costume hats), `wskin`, `mask`, `hat`, `weapon`, `armor`, `fairy`, `monsters`, `my_costumes` (from the inventory, refreshes itself).

## Live data

Texts and bars with these fields refresh 5 times per second. Numbers come from packets; position and camera from game memory.

### Placeholders with a parameter: `{key@variable}`
`{item_name@q1}`, `{inv_count@q1}`, `{skill_name@s1}`, `{up_eq_chance@lvl}`. The variable's value is passed to the key as a number.
Several parameters work too: `{upm_cost@u1@goal}`.

### Reference

| Group | Fields |
|---|---|
| character | `{me}` `{gold}` `{level}` `{joblevel}` `{exp}` `{exp_pct}` `{exp_left}` `{exp_eta}` `{my_id}` |
| place | `{map}` `{map_name}` `{x}` `{y}` `{server}` `{channel}` `{time}` |
| session | `{session}` `{dmg}` `{dps}` (last 10 s) `{hits}` `{misses}` `{crits}` `{maxhit}` `{kills}` |
| earnings | `{exp_gain}` `{exp_h}` `{gold_gain}` `{gold_h}` |
| map | `{monsters}` `{players}` `{npcs}` `{items}` `{nearest}` `{nearest_dist}` `{drop}` |
| boss and raid | `{boss_hp}` `{boss_maxhp}` `{boss_pct}` `{boss_warn}` `{raid_time}` `{raid_best}` `{raid_record}` `{raid_mobs}` `{raid_levers}` `{raid_lives}` `{raid_kills}` `{raid_maxhit}` `{raid_maxhit_name}` `{raid_total}` |
| damage ranking | `{top1_name}` `{top1_dmg}` `{top1_pct}` `{top1_bar}` (same for `top2`…`top9`), `{my_rank}` `{my_dmg}` `{my_pct}` `{my_bar}` |
| packets | `{pkt1}`…`{pkt14}` (newest = 1), `{pkt_total}` `{pkt_filter}` `{pkt_paused}` `{recv}` `{send}` |
| inspector | `{insp_class}` `{insp_rect}` `{insp_path}`: game element under the mouse |
| camera | `{cam_zoom}` `{cam_zoom_min}` `{cam_zoom_max}` `{cam_yaw}` |
| window | `{var:name}` `{slot}`, and in `onPacket` actions also `{p0}`…`{p9}` |
| target | `{target_type}` `{target_id}` |
| language | `{lang}` `{lang_name}` |
| loot log | `{loot_count}` `{loot_kinds}` `{loot_value}` `{loot_gold}` `{loot1}`…`{loot50}` (1 = newest) `{loot_top1}`… `{loot_total}` `{loot_total_value}` |
| quests | `{quest_count}` `{quest1}`… `{quest1_name}` `{quest1_prog}` ("3/10") `{quest1_bar}` (0–100) |
| bestiary (saved between sessions) | `{best_kinds}` `{best_all}` `{best_total}` `{best_bosses}` `{best_last}` `{best1}`… `{best1_name}` `{best1_count}` `{best1_bar}` |
| achievements | `{ach_done}` `{ach_total}` `{ach_pct}` `{ach1}`… ("[+] name" or "[ ] name 3/10") `{ach1_name}` `{ach1_desc}` `{ach1_reward}` `{ach1_prog}` `{ach1_bar}` `{ach_last_name}` `{ach_last_desc}` `{ach_last_reward}` |
| daily tasks | `{daily_done}` `{daily_total}` `{daily_reset}` `{daily1}` `{daily1_bar}`… |
| skills | `{skill_count}` `{skill1}`… |
| buffs | `{buff_count}` `{buff1}` `{buff1_name}` `{buff1_time}` `{buff1_bar}`… |
| toasts | `{toast_any}` `{toast1}`…`{toast3}` |
| events | `{event_name}` `{event_when}` `{event_line}` `{event_bar}` `{event_active}` `{event_visible}` `{week_1}`…`{week_7}` `{week_today}` |
| ranking | `{rank_<list>_title}` `{rank_<list>_1}` `{rank_<list>_1_name}` `{rank_<list>_1_value}` |
| login rewards | `{login_state}` `{login_day}` `{login_today}` `{login_tomorrow}` `{login_d1}`…`{login_d28}` |
| tips and news | `{tip}` `{news1}`…`{news3}` |
| admin and server | `{admin}` `{srv_online}` `{srv_uptime}` `{srv_map1}`… |
| upgrade calculator | `{up_eq_chance@lvl}`; fields `chance`, `bar`, `gold`, `material`, `tries`, `cost`, `total`, `next`, `max`; kinds from `RGData\upgrades.json` (`eq`, `sp`) |
| looks | `{look_<source>_name@var}` `{look_<source>_vnum@var}` `{look_mine_…}` `{look_tried}` `{look_count_mine}` |
| encyclopedia | `{mon_name@m}` `{mon_level@m}` `{mon_kills@m}` `{mon_drop1@m}`… `{mon_total}` |
| item description | `{hover_has}` `{hover_title}` `{hover_line1}`…`{hover_line4}` `{hover_count}` |
| polls | `{poll_q}` `{poll_state}` `{poll_votes}` `{poll_opt1}` `{poll_pct1}` `{poll_bar1}`… |
| look and feel | `{daynight}` `{theme}` |
| party | `{party_has}` `{party1_name}` `{party1_lvl}` `{party1_hp}` `{party1_mp}` `{party1_state}`… |
| wheels | `{wheel_o1}`…`{wheel_o8}` `{wheel_state}` `{wheel_spin}` `{bet_o1}`… `{bet_state}` |
| upgrade manager / SP | `{upm_log1}`… `{upm_summary}` `{upm_cost@u1@goal}` `{upm_tries@u1@goal}` `{upm_mat@u1@goal}` `{spp_level}` `{spp_chance}` `{spp_stones}` `{spp_atk}` `{spp_last}` |
| tutorial | `{tut_text}` `{tut_step}` `{tut_active}` |

The raid ranking counts the damage of every player in the boss fight (`su` and `rboss` packets). The best boss time is saved in `RGStats.ini`.
Names of items, monsters, quests and maps come from `RGData\*.txt`, made from the client files with `tools/data/make_rgdata.py`.

## Actions

`action` (and `onDrop` on a slot) is one action or a list of actions in `[ ]`, run in order.

| `type` | Fields | What it does |
|---|---|---|
| `info` | `text` | in-game message, only the player sees it |
| `recv` | `packet` | feeds the game a packet "from the server"; nothing leaves the PC |
| `send` | `packet` | **sends a packet to the server**; use with care and only where allowed |
| `fog` | `color` | fog colour `#RRGGBB`, `"default"` restores the original |
| `set` | `var`, `value` | sets a counter (`value` may be a placeholder, e.g. `"{p2}"`) |
| `add` | `var`, `value` | adds to a counter |
| `random` | `var`, `min`, `max` | rolls a number into a variable |
| `if` | `var`, `below` or `equals`, `then`, `else` | condition; `then` and `else` are actions |
| `page` | `index` | switches tab (from 0) |
| `close` | | hides the window |
| `show` `hide` `toggle` | `window` (window id) | shows, hides or toggles another window |
| `hide_all` | | hides every window |
| `reset` | `what`: `stats`, `raid`, `log`, `loot`, `all` | resets stats, raid, loot log or the packet viewer |
| `filter` | `text` | packet viewer filter (by packet start, e.g. `su`) |
| `pause` | | pauses the packet viewer |
| `camera` | `rotate`, `tilt`, `zoom`, `zoomMax`, `zoomMaxScale` | rotates, tilts and zooms the camera; `zoomMaxScale: 1.5` lets you zoom out 50 % further |
| `target` | `range` | selects the nearest monster |
| `talk` | `range` | talks to the nearest NPC |
| `walk` | `x`, `y` | walks to a tile (numbers or `{var:…}`) |
| `stop` | | stops the character's action |
| `lang` | `lang` | changes the language (`RGLang\<code>.json`) and rebuilds the windows |
| `skill` | `vnum`, `self` | uses a skill on the target (`self` = on yourself) |
| `useitem` | `vnum` | uses an item from the inventory |
| `toast` | `text` | toast in the corner |
| `sound` | `kind` | plays a sound (`warn`, …) |
| `login_claim` | | claims the login reward |
| `tryon` | `slot`, `vnum` | tries on a look (only on your screen) |
| `tryon_reset` | | removes everything tried on |
| `wear` | `vnum` | equips an item from the inventory (for real) |
| `cinema` | `speed`, `hideUi` | cinema mode: hides the UI and rotates the camera |
| `daynight` | `on`: true / false / `"toggle"` | fog colour by time of day |
| `theme` | `name`: `christmas`, `night`, empty = normal | window theme |
| `screenshot` | | screenshot with the server logo into `Screenshots\` |
| `poll_vote` | `option` | votes in the current poll |
| `wheel_spin` | | spins the wheel of fortune |
| `tutorial` | `do`: `start`, `next`, `prev`, `end` | controls the tutorial |
| `demo` | `on` | showcase mode with sample data |
| `scene` | `name` | screenshot scene from `RGData\scenes.json` |

Example: a roll like card upgrading.

```json
"action": [
  { "type": "random", "var": "roll", "min": 0, "max": 99 },
  { "type": "if", "var": "roll", "below": 40,
    "then": [ { "type": "add", "var": "ok", "value": 1 }, { "type": "info", "text": "Success!" } ],
    "else": [ { "type": "info", "text": "Failed" } ] }
]
```

## Server replies (`onPacket`)

A window can react to a packet sent by the server. The packet's fields are in `{p1}`, `{p2}`… (`{p0}` is the header).

```json
"onPacket": [
  { "header": "rg_result",
    "action": [ { "type": "set", "var": "chance", "value": "{p2}" },
                { "type": "info", "text": "Server: {p1}" } ] }
]
```

The server side pair: a button with a `send` action (e.g. `rg_upgrade 1`) and a handler on the server that replies with e.g. `rg_result success 40 3`.
Without a server you can test it with a `recv` action that feeds the game such a reply. Example: `examples/RGWindows/server_demo.json`.
All packets of the built-in features are listed in [SERVER-PACKETS.md](SERVER-PACKETS.md).

## Events

Used in `showOn` and `onEvent`:
`raid_end`, `achievement`, `daily_done`, `toast`, `boss_warn`, `event_soon`, `event_start`, `login_ready`, `map_change`, `news`, `poll`, `upgrade_done`, `bet_done`, `wheel_done`.

## Translations

`RGLang\<code>.json`: `{"name": "Deutsch", "strings": {"English text": "translation"}, "tips": ["..."]}`.
A whole string is translated together with its placeholders. A missing string stays in English.
Bundled languages: English (built in), Polski, Deutsch, Français, Español, Italiano, Čeština, Türkçe.

## Data files (`RGData`)

| File | What it holds |
|---|---|
| `achievements.json` | achievements and daily tasks counted by the game |
| `events.json` | weekly event schedule |
| `login_rewards.json` | rewards for consecutive login days |
| `wheel.json` | wheel of fortune fields |
| `upgrades.json` | upgrade chances and costs for the calculator |
| `descriptions.json` | custom item descriptions on hover |
| `themes.json` | window themes (colour swaps, title prefix, snow) |
| `tutorial.json` | tutorial steps; `find` = part of a game element's class name (see it with the F3 inspector), `area` = fallback rectangle as a fraction of the screen, `window` = mod window |
| `demo.json` | sample data for showcase mode |
| `scenes.json` | screenshot scenes (window layout, values, theme) |
| `*.txt` | names from the game files (not in the repo, generated locally) |

## Troubleshooting

The mod writes every loaded file (`[windows] loaded …`) and every error (`[windows] bad JSON …`, `unknown element`, `unknown action`) to `RGMod.log`.
Files must be UTF-8; `//` comments are allowed.
