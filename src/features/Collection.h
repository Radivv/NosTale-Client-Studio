#pragma once
#include <string>

// Names from game files, loot log, quests, bestiary and achievements.
// Data: .\RGData\items.txt, monsters.txt, quests.txt, achievements.json
// Progress is saved in .\RGStats.ini (between sessions).
//
// Achievements from the server (packets received by the client):
// rg_ach_def <id> <goal> <name>|<description>|<reward>   - adds / changes an achievement
// rg_ach <id> <progress>                            - sets progress
// rg_ach_done <id>                                  - unlocks it (gold message)
// rg_ach_clear                                      - clears the server's list
// Details and server examples: docs/SERVER-ACHIEVEMENTS.md
namespace Collection
{
    void Init();                                         // loads data, once at startup
    void LoadNames();                                    // names in the current language (folder RGData/<language> or RGData)
    void OnPacket(const std::string& text, bool isSend); // game thread
    void OnKill(int vnum);                               // my hit killed a monster
    void OnBoss(int vnum, bool newRecord);               // boss fight ended
    void AddGold(long long v);
    void AddExp(long long v);
    void Tick();                                         // saves every few seconds
    void Reset(const std::string& what);                 // "loot", "best", "ach"
    bool Value(const std::wstring& key, std::wstring& out);
    std::wstring MonsterName(int vnum);                  // "" when unknown
    std::wstring ItemName(int vnum);
}
