#pragma once
#include <string>
#include <vector>
#include "WidgetKit.h"

// Looks and fun: fitting room, wardrobe, cinema mode, fog by time of day, themes,
// screenshot with logo, polls, monster encyclopedia, item description under the mouse, weekly calendar.
namespace Looks
{
    void Init();
    void OnPacket(const std::string& text, bool isSend);
    void Tick(TLBSWidget* root, int mouseX, int mouseY);
    bool Value(const std::wstring& key, std::wstring& out);

    // dropdown sources: "wings", "suit", "hat", "chat", "wskin", "mask", "weapon", "armor", "monsters", "my_costumes"
    std::vector<std::wstring> ListNames(const std::string& source);
    bool ListIsDynamic(const std::string& source);

    void TryOn(const std::string& slot, int vnum);   // on your screen only
    void TryOnReset();
    void Wear(int vnum);                             // equip from the inventory (for real)
    void Cinema(bool on, float speed, bool hideUi);
    void ToggleCinema(float speed, bool hideUi);
    void SetDayNight(bool on);
    bool DayNight();
    void Screenshot();
    void PollVote(int option);

    // window themes: colours are swapped while building windows
    void SetTheme(const std::string& name);
    const std::string& Theme();
    std::string ThemeColor(const std::string& color);
    std::wstring ThemeTitle(const std::wstring& title);
    bool ThemeSnow();
}
