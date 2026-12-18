# Packets between the server and the mod

Every packet starts with `rg_`. A client without the mod skips them without errors, so the server can send them to every player.
Text after the last field (names, descriptions) may contain spaces and accented letters (in the game's code page). You can also send `^` instead of a space.

Details and a C# example for achievements: [SERVER-ACHIEVEMENTS.md](SERVER-ACHIEVEMENTS.md).

Contents: [Achievements](#achievements-and-daily-tasks) · [Events](#events-bar-at-the-top-centre) · [Toasts](#toasts-top-right-corner) · [Ranking](#ranking) · [Login rewards](#login-rewards) · [Tips and news](#tips-and-news) · [Admin](#admin-and-server-stats) · [Polls](#polls-and-quick-votes-minigames) · [Fog](#fog-colour-from-the-server) · [Upgrade manager](#upgrade-manager-shiftf6) · [SP perfection](#sp-card-perfection-shiftf7) · [Betting](#equipment-betting-shiftf8) · [Wheel of fortune](#wheel-of-fortune-shiftf9) · [Client → server](#client--server)

## Server → client

### Achievements and daily tasks
| Packet | What it does |
|---|---|
| `rg_ach_def <id> <goal> <name>\|<description>\|<reward>` | adds an achievement |
| `rg_ach <id> <progress>` | sets progress |
| `rg_ach_done <id>` | unlocks it (gold window + toast) |
| `rg_ach_clear` | clears the server's achievements |
| `rg_daily_def`, `rg_daily`, `rg_daily_done`, `rg_daily_clear` | the same for daily tasks |
| `rg_daily_reset <seconds>` | time left until the daily reset (countdown in the window) |

### Events (bar at the top centre)
| Packet | What it does |
|---|---|
| `rg_event <id> <starts_in_seconds> <duration_seconds> <name>` | adds or changes an event |
| `rg_event_clear` | removes the server's events (the schedule from `RGData\events.json` stays) |

The bar appears 30 minutes before the start. 5 minutes before and at the start a toast pops up with a sound.
Example: `rg_event invasion 1800 1200 Demon Invasion` starts in 30 minutes and lasts 20 minutes.

### Toasts (top-right corner)
| Packet | What it does |
|---|---|
| `rg_toast <text>` | shows a toast for 7 seconds |

### Ranking
| Packet | What it does |
|---|---|
| `rg_rank_title <list> <title>` | list title, e.g. `rg_rank_title bosses Most bosses defeated` |
| `rg_rank_clear <list>` | clears the list |
| `rg_rank <list> <place> <nick> <value>` | one row, e.g. `rg_rank bosses 1 Radiv 1204` |

Lists in the sample window: `bosses`, `raids`, `achievements`. Add your own with a new page in `ranking.json`.

### Login rewards
| Packet | What it does |
|---|---|
| `rg_login <day> <cycle_length> <claimed 0/1>` | calendar state, e.g. `rg_login 3 7 0` |
| `rg_login_item <day> <reward>` | reward text for that day |

When `claimed = 0` the calendar opens by itself.

### Tips and news
| Packet | What it does |
|---|---|
| `rg_tip <text>` | tip shown on the next map change (instead of a random one from `RGLang`) |
| `rg_news <text>` | server message in a gold window at the top (last 3) |

### Admin and server stats
| Packet | What it does |
|---|---|
| `rg_admin 1` / `rg_admin 0` | turns the admin panel (Ctrl+F12) on / off for this player |
| `rg_srv_online <count>` | players online |
| `rg_srv_uptime <seconds>` | server uptime |
| `rg_srv_clear` | clears the map list |
| `rg_srv_map <map_id> <players> <name>` | one row of the map list |

The admin panel only shows buttons. **The server must check permissions on every command**, because `rg_admin 1` can be faked.

### Polls and quick votes (minigames)
| Packet | Direction | What it does |
|---|---|---|
| `rg_poll <id> <seconds> <question>\|<answer1>\|<answer2>…` | server → client | new poll (up to 6 answers; `0` seconds = no limit); the window opens by itself |
| `rg_poll_vote <id> <answer_number>` | client → server | the player clicked an answer |
| `rg_poll_result <id> <votes> <pct1> <pct2> …` | server → client | live results (bars with percentages) |
| `rg_poll_end <id> [winner_number]` | server → client | end, toast with the result |

Minigame example: `rg_poll gate 15 Which portal?|Left|Middle|Right`. After 15 s the server counts the votes, sends `rg_poll_end gate 2` and acts on it (e.g. opens the middle portal).
The server should accept one vote per character and send `rg_poll_result` after each vote or every few seconds.

### Fog colour from the server
| Packet | What it does |
|---|---|
| `rg_fog <r> <g> <b>` | sets the player's fog colour, e.g. red during an invasion |
| `rg_fog_off` | back to the normal fog (or the time-of-day fog) |

### Upgrade manager (Shift+F6)
| Packet | Direction | What it does |
|---|---|---|
| `rg_upm <goal> <slot1> <slot2> …` | client → server | upgrade the items in these inventory slots (up to 5; `-1` = empty) up to level `goal` |
| `rg_upm_result <slot> <vnum> <new_level> <ok\|fail\|destroy\|fixed>` | server → client | one attempt (a line in the window's log) |
| `rg_upm_done <succeeded> <failed> <destroyed> <gold>` | server → client | summary and toast |
| `rg_upm_clear` | server → client | clears the log |

### SP card perfection (Shift+F7)
| Packet | Direction | What it does |
|---|---|---|
| `rg_spp_req <slot>` | client → server | the player put a card in or clicked "Refresh" |
| `rg_spp_go <slot>` | client → server | perfection attempt |
| `rg_spp <slot> <level> <max> <chance%> <stones> <attack> <defence> <element> <hp>` | server → client | card state (bars) |
| `rg_spp_result <ok\|fail> <text>` | server → client | attempt result (toast) |

### Equipment betting (Shift+F8)
| Packet | Direction | What it does |
|---|---|---|
| `rg_bet <slot> <mode 0/1/2>` | client → server | the player bets an item (safe / risky / all-in) |
| `rg_bet_wheel <field1>\|<field2>\|…` | server → client | custom wheel fields (up to 8) |
| `rg_bet_result <field number from 1> <text>` | server → client | the wheel spins for 3.5 s and stops on this field |

The server always rolls and saves the result. The window only plays the animation.

### Wheel of fortune (Shift+F9)
| Packet | Direction | What it does |
|---|---|---|
| `rg_wheel_spin` | client → server | the player clicked "Spin!" |
| `rg_wheel_items <field1>\|<field2>\|…` | server → client | wheel fields (up to 8); from then on the wheel works through the server only |
| `rg_wheel_state <0\|1> <seconds>` | server → client | 1 = already spun today, seconds until the next spin |
| `rg_wheel_result <field number from 1> <text>` | server → client | the wheel spins for 3.5 s and stops on this field; the server gives the reward |

Without a server the wheel rolls by itself once a day (showcase only, no reward). Fields: `RGData\wheel.json`.

### Party window
No new packets: the mod reads the game's own `pinit` (party members) and `pst` (members' HP and MP). The window shows itself while you are in a party.

## Client → server

| Packet | When |
|---|---|
| `rg_ach_req` | the player asks for the achievement list |
| `rg_rank_req <list>` | ranking opened or "Refresh" clicked (`all` = every list) |
| `rg_login_claim` | "Claim reward" button; the server gives the reward and replies `rg_login … 1` |
| `rg_srv_req` | admin panel open (every 30 s) |
| `rg_admin_news <text>` | an admin posts news; the server broadcasts `rg_news` to everyone |
| `rg_poll_vote`, `rg_upm`, `rg_spp_req`, `rg_spp_go`, `rg_bet`, `rg_wheel_spin` | see the tables above |
| `$Teleport`, `$Summon`, `$CreateItem`, `$Kick`, `$Shout`, `$Invisible`, `$Speed` | admin panel buttons (OpenNos-style commands; change them in `admin.json`) |

Plus ordinary game packets sent by the mod's keys:
* `u_s <castId> <target_type> <target_id>`: a skill from the skill keybind window (Alt+1…6),
* `u_i 1 <character_id> <tab> <slot> 0 0`: an item from the quick bar (Ctrl+1…8),
* `wear <inventory_slot> 0`: the "Wear" button in the wardrobe.

## Minimal example after a player enters the game

```
rg_admin 0
rg_login 3 7 0
rg_login_item 3 10,000 gold
rg_login_item 4 Angel's Feather
rg_event ic 900 900 Instant Combat
rg_daily_reset 43200
rg_daily_def d_foxes 30 Fox hunt|Defeat 30 Foxes|10,000 gold
rg_daily d_foxes 0
rg_news Welcome to the server! Double EXP this weekend.
```

## Testing without a server

**Settings (F10) → Test** and the "Test" / "Server" tabs in the ranking, daily, achievements and admin windows have buttons that fake these packets (a `recv` action).
