#pragma once

// Discord status (Rich Presence) through Discord's local pipe (\\.\pipe\discord-ipc-N).
// Settings: RGMod.ini, section [discord]: app_id, details, state, large_image, large_text, button_label, button_url.
// details/state accept the same {placeholders} as windows, e.g. "Level {level} - {map_name}".
namespace Discord
{
    void Init();
    void Tick();   // game thread: builds the text; sending happens on a separate thread
}
