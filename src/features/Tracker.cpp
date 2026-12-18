#include "Tracker.h"
#include "../demo/Shared.h"
#include "../core/Utils/Logger.h"
#include "../game/GameApi.h"
#include "Collection.h"
#include "Extras.h"
#include "Lang.h"

#include <Windows.h>
#include <deque>
#include <map>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cwctype>
#include <cstdio>

using namespace RGShared;

namespace
{
    // ---------- helpers ----------
    std::vector<std::string> Tokens(const std::string& s)
    {
        std::vector<std::string> out;
        size_t at = 0;
        while (at < s.size())
        {
            const size_t end = s.find(' ', at);
            if (end == std::string::npos) { out.push_back(s.substr(at)); break; }
            out.push_back(s.substr(at, end - at));
            at = end + 1;
        }
        return out;
    }
    long long Ll(const std::vector<std::string>& t, size_t i) { return i < t.size() ? _atoi64(t[i].c_str()) : 0; }
    int I(const std::vector<std::string>& t, size_t i) { return i < t.size() ? atoi(t[i].c_str()) : 0; }

    std::wstring Fmt(long long v)
    {
        // 1250000 -> "1 250 000"
        const bool neg = v < 0;
        unsigned long long u = neg ? 0ULL - static_cast<unsigned long long>(v) : static_cast<unsigned long long>(v);
        std::wstring s = std::to_wstring(u), out;
        int n = 0;
        for (auto it = s.rbegin(); it != s.rend(); ++it) { if (n && n % 3 == 0) out.insert(out.begin(), L' '); out.insert(out.begin(), *it); n++; }
        return neg ? L"-" + out : out;
    }

    std::wstring Short(long long v)
    {
        // 1 400 000 000 -> "1.4B", 990 100 000 -> "990.1M"
        wchar_t buf[32];
        const double d = static_cast<double>(v);
        if (std::fabs(d) >= 1e9) swprintf(buf, 32, L"%.1fB", d / 1e9);
        else if (std::fabs(d) >= 1e6) swprintf(buf, 32, L"%.1fM", d / 1e6);
        else if (std::fabs(d) >= 1e4) swprintf(buf, 32, L"%.1fK", d / 1e3);
        else swprintf(buf, 32, L"%lld", v);
        return buf;
    }

    std::wstring Clock(DWORD ms, bool millis)
    {
        wchar_t buf[32];
        const DWORD s = ms / 1000;
        if (millis) swprintf(buf, 32, L"%lu:%02lu.%03lu", s / 60, s % 60, ms % 1000);
        else if (s >= 3600) swprintf(buf, 32, L"%lu:%02lu:%02lu", s / 3600, (s / 60) % 60, s % 60);
        else swprintf(buf, 32, L"%lu:%02lu", s / 60, s % 60);
        return buf;
    }

    Tracker::EventFn g_event = nullptr;
    void Raise(const char* name)
    {
        Logger::Log("[tracker] event %s", name);
        if (g_event) g_event(name);
    }

    // ---------- ja ----------
    long long g_myId = -1;
    std::string g_myName;

    // ---------- session ----------
    DWORD g_sessionStart = GetTickCount();
    long long g_dmg = 0, g_hits = 0, g_misses = 0, g_kills = 0, g_maxHit = 0, g_crits = 0;
    std::deque<std::pair<DWORD, long long>> g_recent;   // damage of the last 10 s
    long long g_expGained = 0, g_goldGained = 0;
    int g_lastLevel = -1;
    long long g_lastXp = -1, g_lastXpMax = 0, g_lastGold = -1;
    long long g_xp = 0, g_xpMax = 0;

    // ---------- objects on the map (from in/out/mv/su packets) ----------
    struct Ent { int type = 0; int vnum = 0; std::string name; int x = 0, y = 0; int hp = 100; };
    std::map<long long, Ent> g_ents;   // key: type<<32 | id
    long long Key(int type, long long id) { return (static_cast<long long>(type) << 32) | (id & 0xFFFFFFFF); }
    int g_myX = -1, g_myY = -1;

    // ---------- fight / raid ----------
    struct Fighter { std::string name; long long dmg = 0; long long maxHit = 0; long long hits = 0; };
    std::map<long long, Fighter> g_fighters;   // players (id) in this fight
    long long g_bossId = -1;
    int g_bossVnum = 0;
    long long g_bossHp = -1, g_bossMax = -1;
    DWORD g_fightStart = 0, g_fightEnd = 0;
    bool g_fightOn = false;
    long long g_fightMobKills = 0, g_fightHeal = 0;
    long long g_fightMaxHit = 0; std::string g_fightMaxHitName;
    int g_raidMobs = -1, g_raidMobsTotal = -1, g_raidLevers = -1, g_raidLeversTotal = -1, g_raidLives = -1, g_raidLivesMax = -1;
    DWORD g_lastTime = 0, g_bestTime = 0;
    bool g_newRecord = false;

    std::string FighterName(long long id)
    {
        if (id == g_myId) return g_myName.empty() ? "You" : g_myName;
        auto it = g_ents.find(Key(1, id));
        if (it != g_ents.end() && !it->second.name.empty()) return it->second.name;
        return "Player " + std::to_string(id);
    }

    void StartFight()
    {
        g_fighters.clear();
        g_fightStart = GetTickCount();
        g_fightEnd = 0;
        g_fightOn = true;
        g_fightMobKills = 0; g_fightHeal = 0; g_fightMaxHit = 0; g_fightMaxHitName.clear();
        g_newRecord = false;
    }

    void EndFight()
    {
        if (!g_fightOn) return;
        g_fightOn = false;
        g_fightEnd = GetTickCount();
        g_lastTime = g_fightEnd - g_fightStart;
        char key[32]; snprintf(key, 32, "boss_%d", g_bossVnum);
        const DWORD best = static_cast<DWORD>(GetPrivateProfileIntA("records", key, 0, ".\\RGStats.ini"));
        g_newRecord = best == 0 || g_lastTime < best;
        g_bestTime = g_newRecord ? g_lastTime : best;
        if (g_newRecord) { char v[32]; snprintf(v, 32, "%lu", g_lastTime); WritePrivateProfileStringA("records", key, v, ".\\RGStats.ini"); }
        Collection::OnBoss(g_bossVnum, g_newRecord);
        if (g_newRecord) Extras::Toast(Lang::Tr(L"New raid record: ") + Clock(g_lastTime, true));
        Raise("raid_end");
    }

    std::vector<std::pair<long long, Fighter>> Ranking()
    {
        std::vector<std::pair<long long, Fighter>> v(g_fighters.begin(), g_fighters.end());
        std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.second.dmg > b.second.dmg; });
        return v;
    }

    long long FightTotal()
    {
        long long t = 0;
        for (const auto& [id, f] : g_fighters) t += f.dmg;
        return t;
    }

    // ---------- packet viewer ----------
    struct Line { bool send; std::string text; };
    std::deque<Line> g_log;
    std::string g_filter;
    bool g_paused = false;
    unsigned g_logTotal = 0;

    // ---------- inspector ----------
    DWORD g_inspAsked = 0;
    std::wstring g_inspClass = L"-", g_inspRect = L"-", g_inspPath = L"-";

    std::wstring ClassOf(const TLBSWidget* w)
    {
        if (!w || IsBadReadPtr(w, 4)) return L"?";
        const uintptr_t vt = w->vTable;
        if (!vt || IsBadReadPtr(reinterpret_cast<const void*>(vt - 0x2C), 4)) return L"?";
        const auto* name = *reinterpret_cast<const uint8_t* const*>(vt - 0x2C);
        if (!name || IsBadReadPtr(name, 1) || IsBadReadPtr(name, name[0] + 1u)) return L"?";
        return Wide(std::string(reinterpret_cast<const char*>(name + 1), name[0]));
    }

    // deepest visible element under the mouse
    const TLBSWidget* HitTest(const TLBSWidget* w, int mx, int my, int ox, int oy, int depth, std::vector<const TLBSWidget*>& path)
    {
        if (!w || depth > 24 || IsBadReadPtr(w, sizeof(TLBSWidget)) || !w->isVisible) return nullptr;
        const int left = ox + w->rect.left, top = oy + w->rect.top;
        const int right = ox + w->rect.right, bottom = oy + w->rect.bottom;
        const bool inside = mx >= left && mx < right && my >= top && my < bottom;
        if (depth > 0 && !inside) return nullptr;
        path.push_back(w);
        const auto* list = w->childrenList;
        if (list && !IsBadReadPtr(list, 0x10) && list->list && list->count < 4096 && !IsBadReadPtr(list->list, list->count * 4))
        {
            for (int i = static_cast<int>(list->count) - 1; i >= 0; i--)   // last = on top
            {
                if (const TLBSWidget* hit = HitTest(list->list[i], mx, my, left, top, depth + 1, path)) return hit;
            }
        }
        if (depth > 0 && inside) return w;
        path.pop_back();
        return nullptr;
    }

    void Inspect(TLBSWidget* root, int mx, int my)
    {
        std::vector<const TLBSWidget*> path;
        const TLBSWidget* hit = HitTest(root, mx, my, 0, 0, 0, path);
        if (!hit) { g_inspClass = Lang::Tr(L"(nothing)"); g_inspRect = L"-"; g_inspPath = L"-"; return; }
        g_inspClass = ClassOf(hit);
        int ax = 0, ay = 0;
        for (const TLBSWidget* p = hit; p && !IsBadReadPtr(p, sizeof(TLBSWidget)); p = p->parent) { ax += p->rect.left; ay += p->rect.top; }
        wchar_t buf[128];
        swprintf(buf, 128, L"x %d, y %d, %d x %d (w rodzicu %d,%d)", ax, ay, hit->rect.right - hit->rect.left, hit->rect.bottom - hit->rect.top, hit->rect.left, hit->rect.top);
        g_inspRect = buf;
        std::wstring p;
        const size_t from = path.size() > 4 ? path.size() - 4 : 1;
        for (size_t i = from; i < path.size(); i++) { if (!p.empty()) p += L" > "; p += ClassOf(path[i]); }
        g_inspPath = p.empty() ? L"-" : p;
    }
}

namespace Tracker
{
    void SetEventHandler(EventFn fn) { g_event = fn; }
    void RaiseEvent(const char* name) { Raise(name); }
    void SetFilter(const std::string& text) { g_filter = text; }
    void TogglePause() { g_paused = !g_paused; }

    void Reset(const std::string& what)
    {
        if (what == "stats" || what == "all")
        {
            g_sessionStart = GetTickCount();
            g_dmg = g_hits = g_misses = g_kills = g_maxHit = g_crits = 0;
            g_recent.clear();
            g_expGained = g_goldGained = 0;
        }
        if (what == "raid" || what == "all")
        {
            g_fighters.clear(); g_fightOn = false; g_fightStart = g_fightEnd = 0;
            g_bossId = -1; g_bossHp = g_bossMax = -1; g_fightMaxHit = 0; g_fightMaxHitName.clear();
        }
        if (what == "log" || what == "all") { g_log.clear(); g_logTotal = 0; }
        Collection::Reset(what);
    }

    void OnPacket(const std::string& text, bool isSend)
    {
        // preview
        if (!g_paused)
        {
            g_logTotal++;
            g_log.push_back({ isSend, text.substr(0, 160) });
            while (g_log.size() > 300) g_log.pop_front();
        }

        const auto t = Tokens(text);
        if (t.empty()) return;
        const std::string& h = t[0];

        if (isSend)
        {
            if (h == "walk" && t.size() >= 3) { g_myX = I(t, 1); g_myY = I(t, 2); }
            return;
        }

        if (h == "c_info" && t.size() > 6) { g_myName = t[1]; g_myId = Ll(t, 6); }
        else if (h == "c_map" || h == "at")
        {
            g_ents.clear();
            if (h == "at" && t.size() > 4) { g_myX = I(t, 3); g_myY = I(t, 4); if (g_myId < 0) g_myId = Ll(t, 1); }
        }
        else if (h == "in" && t.size() > 5)
        {
            Ent e;
            e.type = I(t, 1);
            long long id;
            if (e.type == 1) { e.name = t[2]; id = Ll(t, 4); e.x = I(t, 5); e.y = I(t, 6); }
            else { e.vnum = I(t, 2); id = Ll(t, 3); e.x = I(t, 4); e.y = I(t, 5); if (e.type != 9 && t.size() > 7) e.hp = I(t, 7); }
            g_ents[Key(e.type, id)] = e;
        }
        else if (h == "out" && t.size() > 2) g_ents.erase(Key(I(t, 1), Ll(t, 2)));
        else if (h == "mv" && t.size() > 4)
        {
            auto it = g_ents.find(Key(I(t, 1), Ll(t, 2)));
            if (it != g_ents.end()) { it->second.x = I(t, 3); it->second.y = I(t, 4); }
        }
        else if (h == "su" && t.size() > 13)
        {
            // su userType userId targetType targetId skill cd anim effect x y alive hp% damage hitMode ...
            const int userType = I(t, 1), targetType = I(t, 3);
            const long long userId = Ll(t, 2), targetId = Ll(t, 4);
            const bool alive = I(t, 11) != 0;
            const int hpPct = I(t, 12);
            const long long dmg = Ll(t, 13);
            const int hitMode = I(t, 14);
            auto it = g_ents.find(Key(targetType, targetId));
            if (it != g_ents.end()) it->second.hp = hpPct;

            if (userType == 1)
            {
                const bool mine = userId == g_myId;
                if (mine)
                {
                    if (dmg > 0) { g_dmg += dmg; g_hits++; g_recent.push_back({ GetTickCount(), dmg }); if (dmg > g_maxHit) g_maxHit = dmg; }
                    else g_misses++;
                    if (hitMode == 3) g_crits++;
                    if (!alive && targetType == 3)
                    {
                        g_kills++;
                        auto k = g_ents.find(Key(3, targetId));
                        Collection::OnKill(k != g_ents.end() ? k->second.vnum : 0);
                    }
                }
                // fight: counted while a boss fight is on or the player hits a monster in a raid
                if (targetType == 3 && (g_fightOn || targetId == g_bossId))
                {
                    if (!g_fightOn) StartFight();
                    Fighter& f = g_fighters[userId];
                    if (f.name.empty()) f.name = FighterName(userId);
                    f.dmg += dmg; f.hits++;
                    if (dmg > f.maxHit) f.maxHit = dmg;
                    if (dmg > g_fightMaxHit) { g_fightMaxHit = dmg; g_fightMaxHitName = f.name; }
                    if (!alive && targetId != g_bossId) g_fightMobKills++;
                }
            }
            if (targetType == 3 && targetId == g_bossId && !alive) { g_bossHp = 0; EndFight(); }
        }
        else if (h == "rboss" && t.size() > 5)
        {
            // rboss type id hp maxhp vnum
            const long long id = Ll(t, 2);
            if (id != g_bossId) { g_bossId = id; g_bossVnum = I(t, 5); }
            const int oldPct = g_bossMax > 0 && g_bossHp >= 0 ? static_cast<int>(100 * g_bossHp / g_bossMax) : 101;
            g_bossHp = Ll(t, 3); g_bossMax = Ll(t, 4);
            const int pct = g_bossMax > 0 ? static_cast<int>(100 * g_bossHp / g_bossMax) : 101;
            for (int mark : { 50, 25, 10 }) if (oldPct > mark && pct <= mark && pct > 0) { Extras::BossWarning(mark); break; }
            if (g_bossHp > 0 && g_bossMax > 0 && !g_fightOn && g_bossHp < g_bossMax) StartFight();
            if (g_bossHp == 0 && g_fightOn) EndFight();
        }
        else if (h == "raidmbf" && t.size() > 6)
        {
            g_raidMobsTotal = I(t, 1); g_raidMobs = I(t, 2); g_raidLeversTotal = I(t, 3); g_raidLevers = I(t, 4);
            g_raidLives = I(t, 5); g_raidLivesMax = I(t, 6);
        }
        else if (h == "lev" && t.size() > 5)
        {
            const int level = I(t, 1);
            const long long xp = Ll(t, 2), xpMax = Ll(t, 5);
            if (g_lastLevel >= 0 && g_lastXp >= 0)
            {
                const long long before = g_expGained;
                if (level == g_lastLevel && xp >= g_lastXp) g_expGained += xp - g_lastXp;
                else if (level > g_lastLevel) g_expGained += (g_lastXpMax - g_lastXp) + xp;
                Collection::AddExp(g_expGained - before);
            }
            g_lastLevel = level; g_lastXp = xp; g_lastXpMax = xpMax;
            g_xp = xp; g_xpMax = xpMax;
        }
        else if (h == "gold" && t.size() > 1)
        {
            const long long gold = Ll(t, 1);
            if (g_lastGold >= 0 && gold > g_lastGold) { g_goldGained += gold - g_lastGold; Collection::AddGold(gold - g_lastGold); }
            g_lastGold = gold;
        }
    }

    void Tick(TLBSWidget* root, int mouseX, int mouseY)
    {
        const DWORD now = GetTickCount();
        while (!g_recent.empty() && now - g_recent.front().first > 10000) g_recent.pop_front();
        // the inspector runs only when some window asks for it
        static DWORD lastInspect = 0;
        Collection::Tick();
        if (root && now - g_inspAsked < 1000 && now - lastInspect >= 150) { lastInspect = now; Inspect(root, mouseX, mouseY); }
    }

    bool Value(const std::wstring& key, std::wstring& out)
    {
        const DWORD now = GetTickCount();
        const double hours = std::max(1.0, static_cast<double>(now - g_sessionStart)) / 3600000.0;
        auto set = [&](const std::wstring& v) { out = v; return true; };

        // session
        if (key == L"session") return set(Clock(now - g_sessionStart, false));
        if (key == L"dmg") return set(Fmt(g_dmg));
        if (key == L"hits") return set(Fmt(g_hits));
        if (key == L"misses") return set(Fmt(g_misses));
        if (key == L"crits") return set(Fmt(g_crits));
        if (key == L"maxhit") return set(Fmt(g_maxHit));
        if (key == L"kills") return set(Fmt(g_kills));
        if (key == L"dps")
        {
            long long sum = 0; for (const auto& r : g_recent) sum += r.second;
            return set(Fmt(sum / 10));
        }
        if (key == L"exp_gain") return set(Fmt(g_expGained));
        if (key == L"exp_h") return set(Fmt(static_cast<long long>(g_expGained / hours)));
        if (key == L"exp_pct") { wchar_t b[16]; swprintf(b, 16, L"%.2f", g_xpMax > 0 ? 100.0 * g_xp / g_xpMax : 0.0); return set(b); }
        if (key == L"exp_left") return set(Fmt(std::max(0LL, g_xpMax - g_xp)));
        if (key == L"exp_eta")
        {
            const double perHour = g_expGained / hours;
            if (perHour <= 0 || g_xpMax <= 0) return set(Lang::Tr(L"collecting data…"));
            const long long sec = static_cast<long long>(std::max(0LL, g_xpMax - g_xp) / perHour * 3600.0);
            wchar_t b[32]; swprintf(b, 32, L"%lld:%02lld:%02lld", sec / 3600, (sec / 60) % 60, sec % 60);
            return set(b);
        }
        if (key == L"gold_gain") return set(Fmt(g_goldGained));
        if (key == L"gold_h") return set(Fmt(static_cast<long long>(g_goldGained / hours)));

        // map
        if (key == L"monsters" || key == L"players" || key == L"npcs" || key == L"items")
        {
            const int type = key == L"players" ? 1 : key == L"npcs" ? 2 : key == L"monsters" ? 3 : 9;
            int n = 0; for (const auto& [k, e] : g_ents) if (e.type == type) n++;
            return set(std::to_wstring(n));
        }
        if (key == L"nearest" || key == L"nearest_dist")
        {
            int px = g_myX, py = g_myY;
            GameApi::PlayerPos(px, py);
            const Ent* best = nullptr; double bd = 1e9;
            for (const auto& [k, e] : g_ents)
            {
                if (e.type != 3 || px < 0) continue;
                const double d = std::hypot(e.x - px, e.y - py);
                if (d < bd) { bd = d; best = &e; }
            }
            if (!best) return set(Lang::Tr(L"none"));
            wchar_t b[96];
            if (key == L"nearest_dist") swprintf(b, 96, L"%.0f", bd);
            else
            {
                std::wstring name = Collection::MonsterName(best->vnum);
                if (name.empty()) name = Lang::Tr(L"monster ") + std::to_wstring(best->vnum);
                swprintf(b, 96, Lang::Tr(L" (%.0f tiles, HP %d%%)").c_str(), bd, best->hp);
                return set(name + b);
            }
            return set(b);
        }

        // raid / fight
        if (key == L"boss_hp") return set(g_bossHp < 0 ? L"-" : Fmt(g_bossHp));
        if (key == L"boss_maxhp") return set(g_bossMax < 0 ? L"-" : Fmt(g_bossMax));
        if (key == L"boss_pct") return set(std::to_wstring(g_bossMax > 0 ? static_cast<int>(100 * g_bossHp / g_bossMax) : 0));
        if (key == L"boss_vnum") return set(std::to_wstring(g_bossVnum));
        if (key == L"raid_time") return set(g_fightOn ? Clock(now - g_fightStart, true) : (g_lastTime ? Clock(g_lastTime, true) : L"-"));
        if (key == L"raid_best") return set(g_bestTime ? Clock(g_bestTime, true) : L"-");
        if (key == L"raid_record") return set(g_newRecord ? Lang::Tr(L"New record!") : L"");
        if (key == L"raid_mobs") return set(g_raidMobs < 0 ? L"-" : std::to_wstring(g_raidMobs) + L"/" + std::to_wstring(g_raidMobsTotal));
        if (key == L"raid_levers") return set(g_raidLevers < 0 ? L"-" : std::to_wstring(g_raidLevers) + L"/" + std::to_wstring(g_raidLeversTotal));
        if (key == L"raid_lives") return set(g_raidLives < 0 ? L"-" : std::to_wstring(g_raidLives) + L"/" + std::to_wstring(g_raidLivesMax));
        if (key == L"raid_kills") return set(Fmt(g_fightMobKills));
        if (key == L"raid_maxhit") return set(Fmt(g_fightMaxHit));
        if (key == L"raid_maxhit_name") return set(g_fightMaxHitName.empty() ? L"-" : Wide(g_fightMaxHitName));
        if (key == L"raid_total") return set(Short(FightTotal()));
        if (key.rfind(L"top", 0) == 0 && key.size() >= 5)
        {
            // top1_name top1_dmg top1_pct top1_bar
            const int n = key[3] - L'0';
            const std::wstring field = key.substr(5);
            const auto r = Ranking();
            if (n < 1 || n > 9) return false;
            if (static_cast<size_t>(n) > r.size()) return set(field == L"name" ? L"-" : L"0");
            const Fighter& f = r[n - 1].second;
            const long long total = std::max(1LL, FightTotal());
            wchar_t b[32];
            if (field == L"name") return set(Wide(f.name));
            if (field == L"dmg") return set(Short(f.dmg));
            if (field == L"pct") { swprintf(b, 32, L"%.2f", 100.0 * f.dmg / total); return set(b); }
            if (field == L"bar") return set(std::to_wstring(static_cast<int>(100 * f.dmg / total)));
            return false;
        }
        if (key == L"my_rank" || key == L"my_dmg" || key == L"my_pct" || key == L"my_bar")
        {
            const auto r = Ranking();
            for (size_t i = 0; i < r.size(); i++)
            {
                if (r[i].first != g_myId) continue;
                const long long total = std::max(1LL, FightTotal());
                wchar_t b[32];
                if (key == L"my_rank") return set(L"#" + std::to_wstring(i + 1));
                if (key == L"my_dmg") return set(Short(r[i].second.dmg));
                if (key == L"my_pct") { swprintf(b, 32, L"%.2f", 100.0 * r[i].second.dmg / total); return set(b); }
                return set(std::to_wstring(static_cast<int>(100 * r[i].second.dmg / total)));
            }
            return set(key == L"my_rank" ? L"-" : L"0");
        }

        // packet viewer: {pkt1} = newest one matching the filter
        if (key.rfind(L"pkt", 0) == 0 && key.size() >= 4 && iswdigit(key[3]))
        {
            const int n = _wtoi(key.c_str() + 3);
            int seen = 0;
            for (auto it = g_log.rbegin(); it != g_log.rend(); ++it)
            {
                if (!g_filter.empty() && it->text.rfind(g_filter, 0) != 0) continue;
                if (++seen == n) return set(Wide(std::string(it->send ? "> " : "< ") + it->text.substr(0, 90)));
            }
            return set(L"");
        }
        if (key == L"pkt_total") return set(Fmt(g_logTotal));
        if (key == L"pkt_paused") return set(g_paused ? Lang::Tr(L"PAUSED") : Lang::Tr(L"live"));
        if (key == L"pkt_filter") return set(g_filter.empty() ? Lang::Tr(L"(all)") : Wide(g_filter));

        // inspector
        if (key == L"insp_class") { g_inspAsked = now; return set(g_inspClass); }
        if (key == L"insp_rect") { g_inspAsked = now; return set(g_inspRect); }
        if (key == L"insp_path") { g_inspAsked = now; return set(g_inspPath); }

        // game memory
        if (key == L"cam_zoom" || key == L"cam_zoom_min" || key == L"cam_zoom_max" || key == L"cam_yaw")
        {
            float v = 0.0f;
            if (!GameApi::CameraValue(Narrow(key), v)) return set(L"-");
            wchar_t b[32]; swprintf(b, 32, L"%.2f", v); return set(b);
        }
        if (key == L"me") return set(g_myName.empty() ? L"?" : Wide(g_myName));
        return Collection::Value(key, out);
    }
}
