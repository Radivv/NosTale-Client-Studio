# Discord status

A player who runs Discord on the same PC shows something like "Playing RG.LAB – Level 80 – NosVille" on their profile, with play time, the server's image and a "Join the server" button.

## Setup (once, done by the server owner)
1. Go to https://discord.com/developers/applications and click **New Application**. The application name is what Discord shows after "Playing" (e.g. your server name).
2. Copy the **Application ID**.
3. Under **Rich Presence → Art Assets** add an image (e.g. the server logo) and name it `logo`.
4. In `RGMod.ini`, section `[discord]`, set `app_id=` to your ID. Optionally set `button_url=` (your website or Discord invite).

`details` and `state` accept the same {placeholders} as windows: `{level}`, `{map_name}`, `{me}`, `{joblevel}`, `{kills}`…
When Discord is not running, the mod does nothing and retries every 30 s.

The mod talks to Discord through its local pipe (`\\.\pipe\discord-ipc-N`) on a worker thread, so the game never waits for Discord.
