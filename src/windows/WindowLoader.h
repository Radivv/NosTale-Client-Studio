#pragma once
#include <string>
#include "WidgetKit.h"

// Windows from JSON files in the game folder: RGWindows\*.json
// Format described in docs/WINDOWS-JSON.md; files are made in RG Widget Studio.
// The folder is checked every second - a changed file = the window is rebuilt right away.
namespace RGWindows
{
    void Tick(TLBSWidget* root, const TickContext& context, int mouseX, int mouseY);
    void OnPacket(const std::string& text, bool isSend);   // windows' "onPacket" actions
    void OnEvent(const std::string& name);                 // windows' "showOn" and "onEvent" (e.g. raid_end)
    void ReloadAll();                                      // rebuild all windows (e.g. new language)
    void SetDemo(bool on);                                 // showcase mode: sample data (RGData\\demo.json)
    void Scene(const std::string& name);                   // screenshot scene (RGData\\scenes.json)
    void Tutorial(const std::string& what);                // tutorial: start, next, prev, end
    void HideAll();                                        // hide all windows
}
