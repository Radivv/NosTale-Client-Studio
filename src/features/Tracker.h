#pragma once
#include <string>
#include "WidgetKit.h"

// Data computed from packets and the game's window tree. Read-only - nothing changes the game.
// Available in JSON windows as {key}, e.g. {dps}, {exp_h}, {top1_name}, {monsters}, {pkt1}, {insp_class}.
namespace Tracker
{
    void OnPacket(const std::string& text, bool isSend);        // game thread
    void Tick(TLBSWidget* root, int mouseX, int mouseY);         // game thread, ~30 times/s
    bool Value(const std::wstring& key, std::wstring& out);     // false = unknown key
    void Reset(const std::string& what);                         // "stats", "raid", "log", "all"
    void SetFilter(const std::string& text);                     // packet viewer filter
    void TogglePause();
    // Events for JSON windows (e.g. "raid_end"); windows subscribe through RGWindows.
    using EventFn = void(*)(const std::string& name);
    void SetEventHandler(EventFn fn);
    void RaiseEvent(const char* name);                           // e.g. "achievement" from Collection
}
