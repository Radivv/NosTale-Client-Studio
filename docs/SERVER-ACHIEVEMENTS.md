# Server-driven achievements

The mod has two sources of achievements:

* **counted by the game** – the list in `RGData\achievements.json` (kills, bosses, loot, gold, level…), progress saved in `RGStats.ini`,
* **the server** – the server sends 4 packets of its own and the "Achievements" window (NUM3) refreshes itself.

The `mode` field in `achievements.json` picks the mode:

| mode     | what runs                                                 |
|----------|-----------------------------------------------------------|
| `local`  | only the list from the file, counted by the game          |
| `server` | only what the server sends (the file's list is ignored)   |
| `both`   | both (default)                                            |

On a private server `server` is the best choice: the server counts progress, so players cannot fake it.

## Packets server → client

| Packet | What it does |
|--------|--------------|
| `rg_ach_def <id> <goal> <name>\|<description>\|<reward>` | adds or changes an achievement (description and reward are optional) |
| `rg_ach <id> <progress>` | sets progress; if progress ≥ goal, it unlocks |
| `rg_ach_done <id>` | unlocks right away: a gold "Achievement unlocked!" window for 6 seconds |
| `rg_ach_clear` | removes everything the server has sent |

* `id` is one word without spaces, e.g. `kill_100_foxes`.
* Name, description and reward may contain spaces and accented letters (in the game's code page). If the server cannot send spaces, use `^` instead.
* An old client without the mod simply skips unknown packets, so players without the mod notice nothing.

## Packet client → server

| Packet | When |
|--------|------|
| `rg_ach_req` | the player clicked "Ask the server for the list" in the achievements window |

The server then replies with the whole list (`rg_ach_clear`, then `rg_ach_def` and `rg_ach` for each achievement).

## Example conversation

When the character enters the game, the server sends the list:

```
rg_ach_clear
rg_ach_def foxes_100 100 Fox terror|Defeat 100 Foxes|Fox costume
rg_ach foxes_100 37
rg_ach_def raid_chicken 1 Kingslayer|Defeat the Chicken King in a raid|5 Raid Boxes
rg_ach_def level_80 80 Veteran|Reach level 80|Angel Wings
rg_ach level_80 64
```

The player kills a fox, the server counts it and sends the new progress:

```
rg_ach foxes_100 38
```

The hundredth fox: the server gives the reward on its side and sends:

```
rg_ach foxes_100 100
```

or `rg_ach_done foxes_100` straight away. The player sees a gold window with the name, description and reward.

## Code sketch: OpenNos-style C# emulator

Only a sketch; class names have to match your emulator (OpenNos, NosCore, WingsEmu…).

```csharp
// 1. Definitions (from the database or hard-coded)
public class Achievement
{
    public string Id;          // "foxes_100"
    public int Target;         // 100
    public string Name, Desc, Reward;
    public Func<Character, int> Progress;   // how progress is counted
}

// 2. Send the whole list (after entering the game and on rg_ach_req)
public static void SendAchievements(ClientSession s)
{
    s.SendPacket("rg_ach_clear");
    foreach (var a in Achievements.All)
    {
        s.SendPacket($"rg_ach_def {a.Id} {a.Target} {a.Name}|{a.Desc}|{a.Reward}");
        s.SendPacket($"rg_ach {a.Id} {a.Progress(s.Character)}");
    }
}

// 3. After a monster dies (where the emulator gives EXP for the kill)
public static void OnMonsterKilled(ClientSession s, short monsterVnum)
{
    s.Character.AddKill(monsterVnum);                 // counter in the database
    foreach (var a in Achievements.All)
    {
        int p = a.Progress(s.Character);
        if (s.Character.IsDone(a.Id)) continue;
        s.SendPacket($"rg_ach {a.Id} {Math.Min(p, a.Target)}");
        if (p >= a.Target)
        {
            s.Character.MarkDone(a.Id);               // saved in the database
            s.Character.GiveReward(a);                // the reward is given by the server!
            s.SendPacket($"rg_ach_done {a.Id}");
        }
    }
}

// 4. Handle the client's packet
[Packet("rg_ach_req")]
public void AchievementRequest(string packet) => SendAchievements(Session);
```

Most important: **the server always gives the reward**. The client only shows a window, so a player with a tampered mod cannot grant themselves anything.

## Testing without a server

The "Achievements" window (NUM3) has a "Server" tab with buttons. Each one fakes one of the packets above (a `recv` action), so you can check the look before anything is added on the server.
