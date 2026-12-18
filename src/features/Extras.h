#pragma once
#include <string>

// Player and server features: inventory, target, skills, buffs, events, toasts, ranking,
// login calendar, tips/news, admin panel, server stats, upgrade calculator.
// Server packets: docs/SERVER-PACKETS.md
namespace Extras
{
    void Init();
    void OnPacket(const std::string& text, bool isSend);
    void Tick();
    bool Value(const std::wstring& key, std::wstring& out);

    bool UseItem(int vnum);                  // u_i for the first slot holding this item
    bool UseSkill(int vnum, bool self);      // u_s on the target (or on yourself)
    int InventoryVnum(int tab, int slot);    // -1 when empty / unknown
    void Toast(const std::wstring& text);    // toast in the corner
    void BossWarning(int pct);               // 50 / 25 / 10
    bool IsAdmin();
    void ClaimLogin();
    void ReloadNames();                      // after a language change
}
