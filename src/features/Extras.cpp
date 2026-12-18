#include "Extras.h"
#include "Lang.h"
#include "Looks.h"
#include "Tracker.h"
#include "../demo/Shared.h"
#include "../core/Utils/Logger.h"

#include <Windows.h>
#include <map>
#include <vector>
#include <deque>
#include <algorithm>
#include <functional>
#include <ctime>
#include <cstdio>
#include <cstdlib>

#pragma warning(push, 0)
#include "nlohmann/json.hpp"
#pragma warning(pop)

using json = nlohmann::json;
using namespace RGShared;

namespace
{
    const char* kStats = ".\\RGStats.ini";

    // ---------- helpers ----------
    std::vector<std::string> Split(const std::string& s, char sep)
    {
        std::vector<std::string> out;
        size_t at = 0;
        for (;;)
        {
            const size_t e = s.find(sep, at);
            out.push_back(s.substr(at, e == std::string::npos ? std::string::npos : e - at));
            if (e == std::string::npos) break;
            at = e + 1;
        }
        return out;
    }
    long long Ll(const std::vector<std::string>& t, size_t i) { return i < t.size() ? _atoi64(t[i].c_str()) : 0; }
    int I(const std::vector<std::string>& t, size_t i) { return i < t.size() ? atoi(t[i].c_str()) : 0; }

    std::string Rest(const std::string& text, int from)
    {
        size_t at = 0;
        for (int i = 0; i < from && at != std::string::npos; i++) { at = text.find(' ', at); if (at != std::string::npos) at++; }
        return at == std::string::npos ? "" : text.substr(at);
    }

    std::wstring ServerText(std::string s)
    {
        for (char& c : s) if (c == '^') c = ' ';
        return Wide(s);
    }

    std::wstring Utf8(const std::string& s)
    {
        if (s.empty()) return L"";
        const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
        std::wstring w(n, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
        return w;
    }

    std::wstring Fmt(long long v)
    {
        const bool neg = v < 0;
        unsigned long long u = neg ? 0ULL - static_cast<unsigned long long>(v) : static_cast<unsigned long long>(v);
        std::wstring s = std::to_wstring(u), out;
        int n = 0;
        for (auto it = s.rbegin(); it != s.rend(); ++it) { if (n && n % 3 == 0) out.insert(out.begin(), L' '); out.insert(out.begin(), *it); n++; }
        return neg ? L"-" + out : out;
    }

    std::wstring Clock(long long sec)
    {
        if (sec < 0) sec = 0;
        wchar_t b[32];
        if (sec >= 3600) swprintf(b, 32, L"%lld:%02lld:%02lld", sec / 3600, (sec / 60) % 60, sec % 60);
        else swprintf(b, 32, L"%lld:%02lld", sec / 60, sec % 60);
        return b;
    }

    std::wstring T(const char* utf8) { return Lang::TrUtf8(utf8); }

    bool ReadAll(const std::string& path, std::string& out)
    {
        HANDLE f = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (f == INVALID_HANDLE_VALUE) return false;
        const DWORD size = GetFileSize(f, nullptr);
        out.assign(size, '\0');
        DWORD got = 0;
        const BOOL ok = size == 0 || ReadFile(f, out.data(), size, &got, nullptr);
        CloseHandle(f);
        out.resize(got);
        if (out.size() >= 3 && static_cast<unsigned char>(out[0]) == 0xEF) out.erase(0, 3);
        return ok != FALSE;
    }

    // RGData\<language>\file, or RGData\file when missing
    std::string DataPath(const char* file)
    {
        const std::string local = ".\\RGData\\" + Lang::Code() + "\\" + file;
        if (GetFileAttributesA(local.c_str()) != INVALID_FILE_ATTRIBUTES) return local;
        return std::string(".\\RGData\\") + file;
    }

    // vnum<TAB>number<TAB>name
    void LoadTable(const std::string& path, const std::function<void(int, int, std::wstring)>& add)
    {
        std::string text;
        if (!ReadAll(path, text)) { Logger::Log("[data] missing file %s", path.c_str()); return; }
        for (std::string line : Split(text, '\n'))
        {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty() || line[0] == '#') continue;
            const auto f = Split(line, '\t');
            if (f.size() < 3) continue;
            add(atoi(f[0].c_str()), atoi(f[1].c_str()), Utf8(f[2]));
        }
    }

    json LoadJson(const std::string& path)
    {
        std::string text;
        if (!ReadAll(path, text)) return json();
        json doc = json::parse(text, nullptr, false, true);
        if (doc.is_discarded()) { Logger::Log("[data] bad JSON %s", path.c_str()); return json(); }
        return doc;
    }

    long long g_myId = -1;

    // ---------- inventory ----------
    struct InvItem { int vnum = -1; long long amount = 0; int rare = 0; int upgrade = 0; };
    std::map<std::pair<int, int>, InvItem> g_inv;   // (tab, slot)
    std::map<int, std::wstring> g_itemNames;

    void InvSet(int tab, const std::string& field)
    {
        const auto f = Split(field, '.');
        if (f.size() < 2) return;
        const int slot = atoi(f[0].c_str()), vnum = atoi(f[1].c_str());
        if (vnum < 0) { g_inv.erase({ tab, slot }); return; }
        long long amount = 1;
        int rare = 0, upgrade = 0;
        if (tab != 0 && f.size() > 2) amount = std::max(1LL, _atoi64(f[2].c_str()));
        if (tab == 0 && f.size() > 3) { rare = atoi(f[2].c_str()); upgrade = atoi(f[3].c_str()); }   // equipment: slot.vnum.rarity.upgrade
        g_inv[{ tab, slot }] = { vnum, amount, rare, upgrade };
    }

    long long InvCount(int vnum)
    {
        long long n = 0;
        for (const auto& [k, v] : g_inv) if (v.vnum == vnum) n += v.amount;
        return n;
    }

    // ---------- target and skills ----------
    int g_targetType = 0;
    long long g_targetId = -1;
    struct SkillInfo { int castId = 0; std::wstring name; };
    std::map<int, SkillInfo> g_skillData;
    std::vector<int> g_mySkills;

    // ---------- buffs ----------
    struct Buff { int card = 0; DWORD start = 0; DWORD length = 0; };
    std::vector<Buff> g_buffs;
    std::map<int, std::wstring> g_cardNames;

    // ---------- toasts ----------
    struct ToastLine { std::wstring text; DWORD at; };
    std::deque<ToastLine> g_toasts;

    // ---------- events ----------
    struct EventDef { std::wstring name; std::vector<int> minutes; int duration = 15; std::vector<int> days; };
    std::vector<EventDef> g_localEvents;
    struct ServerEvent { std::string id; std::wstring name; time_t start = 0; time_t end = 0; };
    std::vector<ServerEvent> g_serverEvents;
    struct EventNow { std::wstring name; time_t start = 0, end = 0; bool valid = false; } g_event;
    std::string g_soonFired, g_startFired;

    // ---------- ranking ----------
    struct RankRow { std::wstring name, value; };
    struct RankList { std::wstring title; std::map<int, RankRow> rows; };
    std::map<std::string, RankList> g_ranks;

    // ---------- login rewards ----------
    int g_loginDay = 1, g_loginCycle = 7;
    bool g_loginClaimed = false, g_loginServer = false, g_loginChecked = false;
    std::map<int, std::wstring> g_loginRewards;

    // ---------- tips / news ----------
    std::wstring g_tip;
    std::deque<std::wstring> g_news;

    // ---------- admin / stats ----------
    bool g_admin = false;
    long long g_srvOnline = -1, g_srvUptime = -1;
    DWORD g_srvUptimeAt = 0;
    std::vector<std::pair<std::wstring, long long>> g_srvMaps;

    // ---------- upgrades ----------
    json g_upgrade;

    // ---------- maps ----------
    struct MapRange { int from, to; std::wstring name; };
    std::vector<MapRange> g_maps;
    int g_mapId = -1;

    // ---------- party ----------
    struct Member { long long id = 0; std::wstring name; int level = 0, hp = 100, mp = 100, cls = 0; bool me = false; };
    std::vector<Member> g_party;

    Member* FindMember(long long id)
    {
        for (Member& m : g_party) if (m.id == id) return &m;
        return nullptr;
    }

    // ---------- boss ----------
    std::wstring g_bossWarn;

    int Today()
    {
        const time_t t = time(nullptr);
        tm lt{}; localtime_s(&lt, &t);
        return (lt.tm_year + 1900) * 10000 + (lt.tm_mon + 1) * 100 + lt.tm_mday;
    }

    int Yesterday()
    {
        const time_t t = time(nullptr) - 86400;
        tm lt{}; localtime_s(&lt, &t);
        return (lt.tm_year + 1900) * 10000 + (lt.tm_mon + 1) * 100 + lt.tm_mday;
    }

    void LoadEvents()
    {
        g_localEvents.clear();
        const json doc = LoadJson(".\\RGData\\events.json");
        if (!doc.is_object() || !doc.contains("events") || !doc["events"].is_array()) return;
        for (const json& e : doc["events"])
        {
            EventDef d;
            d.name = Utf8(e.value("name", std::string("Event")));
            d.duration = e.value("duration", 15);
            if (e.contains("times") && e["times"].is_array())
                for (const json& t : e["times"]) if (t.is_string())
                {
                    int h = 0, m = 0;
                    if (sscanf_s(t.get<std::string>().c_str(), "%d:%d", &h, &m) >= 1) d.minutes.push_back(h * 60 + m);
                }
            if (e.contains("days") && e["days"].is_array()) for (const json& x : e["days"]) if (x.is_number()) d.days.push_back(x.get<int>());
            g_localEvents.push_back(d);
        }
        Logger::Log("[events] local schedule: %u", static_cast<unsigned>(g_localEvents.size()));
    }

    void UpdateEvent()
    {
        const time_t now = time(nullptr);
        EventNow best;
        auto consider = [&](const std::wstring& name, time_t start, time_t end)
        {
            if (end <= now) return;
            const bool active = start <= now;
            const bool bestActive = best.valid && best.start <= now;
            if (!best.valid || (active && !bestActive) || (active == bestActive && start < best.start)) best = { Lang::Tr(name), start, end, true };
        };
        for (const ServerEvent& e : g_serverEvents) consider(e.name, e.start, e.end);
        tm lt{}; localtime_s(&lt, &now);
        const time_t midnight = now - (lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec);
        for (const EventDef& d : g_localEvents)
            for (int dayOffset = -1; dayOffset <= 1; dayOffset++)
            {
                const int wday = ((lt.tm_wday + dayOffset) % 7 + 7) % 7;
                const int dayNum = wday == 0 ? 7 : wday;   // 1 = Monday ... 7 = Sunday
                if (!d.days.empty() && std::find(d.days.begin(), d.days.end(), dayNum) == d.days.end()) continue;
                for (int m : d.minutes)
                {
                    const time_t start = midnight + dayOffset * 86400 + m * 60;
                    consider(d.name, start, start + d.duration * 60);
                }
            }
        g_event = best;
        if (!best.valid) return;
        const std::string key = Narrow(best.name) + "@" + std::to_string(best.start);
        if (best.start > now && best.start - now <= 300 && g_soonFired != key)
        {
            g_soonFired = key;
            Extras::Toast(best.name + T(" in 5 minutes!"));
            Tracker::RaiseEvent("event_soon");
        }
        if (best.start <= now && g_startFired != key)
        {
            g_startFired = key;
            Extras::Toast(best.name + T(" – starting!"));
            Tracker::RaiseEvent("event_start");
            MessageBeep(MB_ICONASTERISK);
        }
    }

    void LoginCheck()
    {
        if (g_loginChecked || g_loginServer) return;
        g_loginChecked = true;
        const int today = Today();
        const int last = GetPrivateProfileIntA("login", "last", 0, kStats);
        int day = GetPrivateProfileIntA("login", "day", 0, kStats);
        if (last != today)
        {
            day = last == Yesterday() ? day % g_loginCycle + 1 : 1;
            WritePrivateProfileStringA("login", "last", std::to_string(today).c_str(), kStats);
            WritePrivateProfileStringA("login", "day", std::to_string(day).c_str(), kStats);
            WritePrivateProfileStringA("login", "claimed", "0", kStats);
        }
        g_loginDay = std::max(1, day);
        g_loginClaimed = GetPrivateProfileIntA("login", "claimed", 0, kStats) != 0;
        if (!g_loginClaimed) Tracker::RaiseEvent("login_ready");
    }

    void LoadLoginRewards()
    {
        const json doc = LoadJson(".\\RGData\\login_rewards.json");
        if (!doc.is_object()) return;
        g_loginCycle = std::clamp(doc.value("cycle", 7), 1, 28);
        if (doc.contains("rewards") && doc["rewards"].is_array())
        {
            int d = 1;
            for (const json& r : doc["rewards"]) if (r.is_string()) g_loginRewards[d++] = Utf8(r.get<std::string>());
        }
    }

    // "up_eq_chance:5" etc.
    bool UpgradeValue(const std::wstring& key, std::wstring& out)
    {
        // up_<kind>_<field>:<level>
        const size_t colon = key.find(L':');
        if (colon == std::wstring::npos) return false;
        const std::string left = Narrow(key.substr(3, colon - 3));
        const int level = _wtoi(key.c_str() + colon + 1);
        const size_t us = left.rfind('_');
        if (us == std::string::npos) return false;
        const std::string kind = left.substr(0, us), field = left.substr(us + 1);
        if (!g_upgrade.is_object() || !g_upgrade.contains(kind)) { out = L"-"; return true; }
        const json& k = g_upgrade[kind];
        auto arr = [&](const char* name, int i) -> double
        {
            if (!k.contains(name) || !k[name].is_array() || i < 0 || i >= static_cast<int>(k[name].size())) return 0.0;
            return k[name][i].get<double>();
        };
        const int maxLevel = k.contains("chance") ? static_cast<int>(k["chance"].size()) : 0;
        if (field == "max") { out = std::to_wstring(maxLevel); return true; }
        if (level < 0 || level >= maxLevel) { out = L"-"; return true; }
        const double chance = arr("chance", level), gold = arr("gold", level), mat = arr("material", level);
        const double tries = chance > 0 ? 100.0 / chance : 0.0;
        wchar_t b[64];
        if (field == "chance") { swprintf(b, 64, L"%.0f%%", chance); out = b; return true; }
        if (field == "bar") { out = std::to_wstring(static_cast<int>(chance)); return true; }
        if (field == "gold") { out = Fmt(static_cast<long long>(gold)); return true; }
        if (field == "material") { out = Fmt(static_cast<long long>(mat)); return true; }
        if (field == "tries") { swprintf(b, 64, L"%.1f", tries); out = b; return true; }
        if (field == "cost") { out = Fmt(static_cast<long long>(gold * tries)); return true; }
        if (field == "total")
        {
            double sum = 0;
            for (int i = 0; i <= level; i++) { const double c = arr("chance", i); if (c > 0) sum += arr("gold", i) * 100.0 / c; }
            out = Fmt(static_cast<long long>(sum));
            return true;
        }
        if (field == "next") { out = std::to_wstring(level) + L" → " + std::to_wstring(level + 1); return true; }
        return false;
    }

    int Index(const std::wstring& key, const wchar_t* prefix, std::wstring& rest)
    {
        const size_t n = wcslen(prefix);
        if (key.compare(0, n, prefix) != 0 || key.size() <= n || !iswdigit(key[n])) return 0;
        size_t i = n;
        int v = 0;
        while (i < key.size() && iswdigit(key[i])) v = v * 10 + (key[i++] - L'0');
        rest = key.substr(i);
        return v;
    }

    std::wstring ItemName(int vnum)
    {
        auto it = g_itemNames.find(vnum);
        return it == g_itemNames.end() ? T("item") + L" " + std::to_wstring(vnum) : it->second;
    }
}

namespace Extras
{
    void ReloadNames()
    {
        g_itemNames.clear(); g_skillData.clear(); g_cardNames.clear();
        LoadTable(DataPath("items.txt"), [](int v, int, std::wstring n) { g_itemNames[v] = std::move(n); });
        LoadTable(DataPath("skills.txt"), [](int v, int cast, std::wstring n) { g_skillData[v] = { cast, std::move(n) }; });
        LoadTable(DataPath("cards.txt"), [](int v, int, std::wstring n) { g_cardNames[v] = std::move(n); });
        g_maps.clear();
        LoadTable(DataPath("maps.txt"), [](int from, int to, std::wstring n) { g_maps.push_back({ from, to, std::move(n) }); });
        Logger::Log("[data] items %u, skills %u, cards %u", static_cast<unsigned>(g_itemNames.size()),
            static_cast<unsigned>(g_skillData.size()), static_cast<unsigned>(g_cardNames.size()));
    }

    void Init()
    {
        static bool done = false;
        if (done) return;
        done = true;
        ReloadNames();
        LoadEvents();
        LoadLoginRewards();
        g_upgrade = LoadJson(".\\RGData\\upgrades.json");
        g_admin = GetPrivateProfileIntA("mod", "admin", 0, ".\\RGMod.ini") != 0;
        g_tip = Lang::Tip();
    }

    bool IsAdmin() { return g_admin; }

    void Toast(const std::wstring& text)
    {
        g_toasts.push_front({ text, GetTickCount() });
        while (g_toasts.size() > 3) g_toasts.pop_back();
        Tracker::RaiseEvent("toast");
    }

    void BossWarning(int pct)
    {
        g_bossWarn = T("Boss has ") + std::to_wstring(pct) + L"% " + T("HP left!");
        MessageBeep(MB_ICONEXCLAMATION);
        Tracker::RaiseEvent("boss_warn");
    }

    int InventoryVnum(int tab, int slot)
    {
        auto it = g_inv.find({ tab, slot });
        return it == g_inv.end() ? -1 : it->second.vnum;
    }

    bool UseItem(int vnum)
    {
        if (vnum <= 0) return false;
        for (int tab : { 1, 2, 0 })
            for (const auto& [k, v] : g_inv)
                if (k.first == tab && v.vnum == vnum)
                {
                    SendToServer("u_i 1 " + std::to_string(g_myId) + " " + std::to_string(k.first) + " " + std::to_string(k.second) + " 0 0");
                    return true;
                }
        Toast(T("Not in inventory: ") + ItemName(vnum));
        return false;
    }

    bool UseSkill(int vnum, bool self)
    {
        auto it = g_skillData.find(vnum);
        if (it == g_skillData.end()) { Toast(T("Unknown skill ") + std::to_wstring(vnum)); return false; }
        int type = 1; long long id = g_myId;
        if (!self && g_targetId >= 0) { type = g_targetType; id = g_targetId; }
        SendToServer("u_s " + std::to_string(it->second.castId) + " " + std::to_string(type) + " " + std::to_string(id));
        return true;
    }

    void ClaimLogin()
    {
        SendToServer("rg_login_claim");
        if (!g_loginServer && !g_loginClaimed)
        {
            g_loginClaimed = true;
            WritePrivateProfileStringA("login", "claimed", "1", kStats);
            auto r = g_loginRewards.find(g_loginDay);
            Toast(T("Claimed reward for day ") + std::to_wstring(g_loginDay) + (r != g_loginRewards.end() ? L": " + r->second : L""));
        }
    }

    void OnPacket(const std::string& text, bool isSend)
    {
        const auto t = Split(text, ' ');
        if (t.empty()) return;
        const std::string& h = t[0];

        if (isSend)
        {
            if (h == "ncif" && t.size() > 2) { g_targetType = I(t, 1); g_targetId = Ll(t, 2); }
            return;
        }

        if (h == "c_info" && t.size() > 6) { g_myId = Ll(t, 6); LoginCheck(); }
        else if (h == "c_map") { g_tip = Lang::Tip(); g_targetId = -1; g_mapId = I(t, 2); Tracker::RaiseEvent("map_change"); }
        // pinit <count> <type|id|position|level|nick|0|gender|class|look|hero_level> ...
        else if (h == "pinit")
        {
            std::vector<Member> now;
            for (size_t i = 2; i < t.size(); i++)
            {
                auto f = Split(t[i], '|');
                if (f.size() < 5) f = Split(t[i], '.');
                if (f.size() < 5 || f[0] != "1") continue;   // players only (no pets)
                Member m;
                m.id = _atoi64(f[1].c_str()); m.level = atoi(f[3].c_str()); m.name = Wide(f[4]);
                m.cls = f.size() > 7 ? atoi(f[7].c_str()) : 0;
                m.me = m.id == g_myId;
                if (const Member* old = FindMember(m.id)) { m.hp = old->hp; m.mp = old->mp; }
                now.push_back(m);
            }
            g_party = now;
        }
        // pst <type> <id> <position> <hp%> <mp%> <hp> <mp> ...
        else if (h == "pst" && t.size() > 5 && I(t, 1) == 1)
        {
            if (Member* m = FindMember(Ll(t, 2))) { m->hp = I(t, 4); m->mp = I(t, 5); }
        }
        else if (h == "inv" && t.size() > 1)
        {
            const int tab = I(t, 1);
            for (auto it = g_inv.begin(); it != g_inv.end();) it = it->first.first == tab ? g_inv.erase(it) : std::next(it);
            for (size_t i = 2; i < t.size(); i++) InvSet(tab, t[i]);
        }
        else if (h == "ivn" && t.size() > 2) InvSet(I(t, 1), t[2]);
        else if (h == "ski" && t.size() > 3)
        {
            g_mySkills.clear();
            for (size_t i = 3; i < t.size(); i++) { const int v = atoi(t[i].c_str()); if (v > 0) g_mySkills.push_back(v); }
        }
        // bf type id charge.card.time level   (time in 0.1 s, 0 = ended)
        else if (h == "bf" && t.size() > 3 && Ll(t, 2) == g_myId)
        {
            const auto f = Split(t[3], '.');
            if (f.size() >= 3)
            {
                const int card = atoi(f[1].c_str());
                const long long tenth = _atoi64(f[2].c_str());
                g_buffs.erase(std::remove_if(g_buffs.begin(), g_buffs.end(), [&](const Buff& b) { return b.card == card; }), g_buffs.end());
                if (tenth > 0) g_buffs.push_back({ card, GetTickCount(), static_cast<DWORD>(tenth * 100) });
            }
        }
        // ----- server packets rg_* -----
        else if (h == "rg_toast") Toast(ServerText(Rest(text, 1)));
        else if (h == "rg_event" && t.size() > 4)
        {
            const time_t now = time(nullptr);
            g_serverEvents.erase(std::remove_if(g_serverEvents.begin(), g_serverEvents.end(), [&](const ServerEvent& e) { return e.id == t[1]; }), g_serverEvents.end());
            ServerEvent e{ t[1], ServerText(Rest(text, 4)), now + Ll(t, 2), now + Ll(t, 2) + Ll(t, 3) };
            g_serverEvents.push_back(e);
            UpdateEvent();
        }
        else if (h == "rg_event_clear") { g_serverEvents.clear(); UpdateEvent(); }
        else if (h == "rg_rank_title" && t.size() > 2) g_ranks[t[1]].title = ServerText(Rest(text, 2));
        else if (h == "rg_rank" && t.size() > 4) g_ranks[t[1]].rows[I(t, 2)] = { ServerText(t[3]), ServerText(Rest(text, 4)) };
        else if (h == "rg_rank_clear" && t.size() > 1) g_ranks[t[1]].rows.clear();
        else if (h == "rg_login" && t.size() > 3)
        {
            g_loginServer = true;
            g_loginDay = std::max(1, I(t, 1)); g_loginCycle = std::clamp(I(t, 2), 1, 28); g_loginClaimed = I(t, 3) != 0;
            if (!g_loginClaimed) Tracker::RaiseEvent("login_ready");
        }
        else if (h == "rg_login_item" && t.size() > 2) g_loginRewards[I(t, 1)] = ServerText(Rest(text, 2));
        else if (h == "rg_news" && t.size() > 1)
        {
            g_news.push_front(ServerText(Rest(text, 1)));
            while (g_news.size() > 5) g_news.pop_back();
            Tracker::RaiseEvent("news");
        }
        else if (h == "rg_tip" && t.size() > 1) g_tip = ServerText(Rest(text, 1));
        else if (h == "rg_admin" && t.size() > 1) g_admin = I(t, 1) != 0;
        else if (h == "rg_srv_online" && t.size() > 1) g_srvOnline = Ll(t, 1);
        else if (h == "rg_srv_uptime" && t.size() > 1) { g_srvUptime = Ll(t, 1); g_srvUptimeAt = GetTickCount(); }
        else if (h == "rg_srv_clear") g_srvMaps.clear();
        else if (h == "rg_srv_map" && t.size() > 3) g_srvMaps.push_back({ ServerText(Rest(text, 3)) + L" (" + Wide(t[1]) + L")", Ll(t, 2) });
    }

    void Tick()
    {
        static DWORD last = 0;
        const DWORD now = GetTickCount();
        if (now - last < 1000) return;
        last = now;
        UpdateEvent();
        while (!g_toasts.empty() && now - g_toasts.back().at > 7000) g_toasts.pop_back();
        g_buffs.erase(std::remove_if(g_buffs.begin(), g_buffs.end(), [&](const Buff& b) { return now - b.start >= b.length; }), g_buffs.end());
    }

    bool Value(const std::wstring& key, std::wstring& out)
    {
        auto set = [&](const std::wstring& v) { out = v; return true; };
        std::wstring rest;
        int n;
        const time_t now = time(nullptr);

        // ----- with a parameter: key:number (in a window: {key@variable}) -----
        if (key.rfind(L"up_", 0) == 0 && key.find(L':') != std::wstring::npos) return UpgradeValue(key, out);
        if (key.rfind(L"item_name:", 0) == 0) { const int v = _wtoi(key.c_str() + 10); return set(v > 0 ? ItemName(v) : T("(empty)")); }
        if (key.rfind(L"inv_upgrade:", 0) == 0 || key.rfind(L"inv_rare:", 0) == 0 || key.rfind(L"inv_slot:", 0) == 0)
        {
            const int v = _wtoi(key.c_str() + key.find(L':') + 1);
            for (const auto& [k, it] : g_inv)
                if (it.vnum == v && v > 0)
                {
                    if (key[4] == L'u') return set(std::to_wstring(it.upgrade));
                    if (key[4] == L'r') return set(std::to_wstring(it.rare));
                    return set(std::to_wstring(k.second));
                }
            return set(key[4] == L's' ? L"-1" : L"-");
        }
        // upm_cost:<vnum>:<goal> - average upgrade cost from the current level to the goal (RGData\upgrades.json, "eq")
        if (key.rfind(L"upm_cost:", 0) == 0 || key.rfind(L"upm_tries:", 0) == 0 || key.rfind(L"upm_mat:", 0) == 0)
        {
            int vnum = 0, target = 0;
            swscanf_s(key.c_str() + key.find(L':') + 1, L"%d:%d", &vnum, &target);
            int from = -1;
            for (const auto& [k, it] : g_inv) if (it.vnum == vnum && vnum > 0) { from = it.upgrade; break; }
            if (from < 0 || !g_upgrade.is_object() || !g_upgrade.contains("eq")) return set(L"-");
            const json& eq = g_upgrade["eq"];
            double gold = 0, tries = 0, mat = 0;
            for (int lvl = from; lvl < target; lvl++)
            {
                if (!eq.contains("chance") || lvl >= static_cast<int>(eq["chance"].size())) break;
                const double c = eq["chance"][lvl].get<double>();
                if (c <= 0) continue;
                const double t = 100.0 / c;
                tries += t;
                if (eq.contains("gold") && lvl < static_cast<int>(eq["gold"].size())) gold += eq["gold"][lvl].get<double>() * t;
                if (eq.contains("material") && lvl < static_cast<int>(eq["material"].size())) mat += eq["material"][lvl].get<double>() * t;
            }
            if (key[4] == L'c') return set(Fmt(static_cast<long long>(gold)));
            if (key[4] == L'm') return set(Fmt(static_cast<long long>(mat)));
            wchar_t b[32]; swprintf(b, 32, L"%.1f", tries); return set(b);
        }
        if (key.rfind(L"inv_count:", 0) == 0) return set(Fmt(InvCount(_wtoi(key.c_str() + 10))));
        if (key.rfind(L"skill_name:", 0) == 0)
        {
            auto it = g_skillData.find(_wtoi(key.c_str() + 11));
            return set(it == g_skillData.end() ? T("(none)") : it->second.name);
        }

        // ----- target / me -----
        if (key == L"target_type") return set(std::to_wstring(g_targetType));
        if (key == L"target_id") return set(std::to_wstring(g_targetId));
        if (key == L"my_id") return set(std::to_wstring(g_myId));
        if (key == L"lang") return set(Wide(Lang::Code()));
        if (key == L"lang_name") return set(Lang::Name());

        // ----- my skills -----
        if (key == L"skill_count") return set(std::to_wstring(g_mySkills.size()));
        if ((n = Index(key, L"skill", rest)) > 0)
        {
            if (static_cast<size_t>(n) > g_mySkills.size()) return set(L"");
            const int v = g_mySkills[n - 1];
            auto it = g_skillData.find(v);
            return set((it == g_skillData.end() ? std::to_wstring(v) : it->second.name) + L"  [" + std::to_wstring(v) + L"]");
        }

        // ----- buffs -----
        if (key == L"buff_count") return set(std::to_wstring(g_buffs.size()));
        if ((n = Index(key, L"buff", rest)) > 0)
        {
            if (static_cast<size_t>(n) > g_buffs.size()) return set(rest == L"_bar" ? L"0" : L"");
            const Buff& b = g_buffs[n - 1];
            const DWORD left = b.length - std::min(b.length, GetTickCount() - b.start);
            auto it = g_cardNames.find(b.card);
            const std::wstring name = it == g_cardNames.end() ? T("Effect") + L" " + std::to_wstring(b.card) : it->second;
            if (rest == L"_bar") return set(std::to_wstring(b.length ? static_cast<int>(100ULL * left / b.length) : 0));
            if (rest == L"_name") return set(name);
            if (rest == L"_time") return set(Clock(left / 1000));
            return set(name + L"  " + Clock(left / 1000));
        }

        // ----- toasts -----
        if (key == L"toast_any") return set(g_toasts.empty() ? L"0" : L"1");
        if ((n = Index(key, L"toast", rest)) > 0) return set(static_cast<size_t>(n) <= g_toasts.size() ? g_toasts[n - 1].text : L"");

        // ----- events -----
        if (key == L"event_name") return set(g_event.valid ? g_event.name : T("no events"));
        if (key == L"event_active") return set(g_event.valid && g_event.start <= now ? L"1" : L"0");
        if (key == L"event_visible") return set(g_event.valid && (g_event.start <= now || g_event.start - now <= 1800) ? L"1" : L"0");
        if (key == L"event_when")
        {
            if (!g_event.valid) return set(L"");
            if (g_event.start <= now) return set(T("ends in ") + Clock(g_event.end - now));
            return set(T("starts in ") + Clock(g_event.start - now));
        }
        if (key == L"event_line")
        {
            if (!g_event.valid) return set(T("no events"));
            return set(g_event.name + L"  –  " + (g_event.start <= now ? T("ends in ") + Clock(g_event.end - now) : T("starts in ") + Clock(g_event.start - now)));
        }
        if (key == L"event_bar")
        {
            if (!g_event.valid) return set(L"0");
            if (g_event.start <= now) return set(std::to_wstring(static_cast<int>(100 * (g_event.end - now) / std::max<time_t>(1, g_event.end - g_event.start))));
            return set(std::to_wstring(static_cast<int>(100 - std::min<time_t>(100, (g_event.start - now) * 100 / 1800))));
        }

        // ----- ranking: rank_<list>_<place>[_name|_value], rank_<list>_title -----
        if (key.rfind(L"rank_", 0) == 0)
        {
            const std::string k = Narrow(key.substr(5));
            const auto parts = Split(k, '_');
            if (parts.size() >= 2)
            {
                // a list name may contain underscores: the last parts are place and field
                std::string field, list;
                int pos = 0;
                if (parts.back() == "title") { list = k.substr(0, k.size() - 6); return set(g_ranks[list].title); }
                if (parts.back() == "name" || parts.back() == "value") { field = parts.back(); pos = atoi(parts[parts.size() - 2].c_str()); list = k.substr(0, k.size() - field.size() - parts[parts.size() - 2].size() - 2); }
                else { pos = atoi(parts.back().c_str()); list = k.substr(0, k.size() - parts.back().size() - 1); }
                const RankList& r = g_ranks[list];
                auto it = r.rows.find(pos);
                if (it == r.rows.end()) return set(field.empty() ? std::to_wstring(pos) + L". -" : L"-");
                if (field == "name") return set(it->second.name);
                if (field == "value") return set(it->second.value);
                return set(std::to_wstring(pos) + L". " + it->second.name + L"  –  " + it->second.value);
            }
        }

        // ----- login rewards -----
        if (key == L"login_day") return set(std::to_wstring(g_loginDay));
        if (key == L"login_cycle") return set(std::to_wstring(g_loginCycle));
        if (key == L"login_state") return set(g_loginClaimed ? T("Today's reward claimed") : T("Your reward is waiting!"));
        if (key == L"login_today" || key == L"login_tomorrow")
        {
            const int d = key == L"login_today" ? g_loginDay : g_loginDay % g_loginCycle + 1;
            auto r = g_loginRewards.find(d);
            return set(r == g_loginRewards.end() ? L"-" : Lang::Tr(r->second));
        }
        if ((n = Index(key, L"login_d", rest)) > 0)
        {
            if (n > g_loginCycle) return set(L"");
            auto r = g_loginRewards.find(n);
            const std::wstring reward = r == g_loginRewards.end() ? L"?" : Lang::Tr(r->second);
            const wchar_t* mark = n < g_loginDay || (n == g_loginDay && g_loginClaimed) ? L"[+] " : n == g_loginDay ? L">>  " : L"     ";
            return set(mark + T("Day") + L" " + std::to_wstring(n) + L": " + reward);
        }

        // ----- tips / news -----
        if (key == L"tip") return set(g_tip.empty() ? Lang::Tip() : g_tip);
        if ((n = Index(key, L"news", rest)) > 0) return set(static_cast<size_t>(n) <= g_news.size() ? g_news[n - 1] : L"");

        // ----- admin / server -----
        if (key == L"admin") return set(g_admin ? L"1" : L"0");
        if (key == L"srv_online") return set(g_srvOnline < 0 ? L"-" : Fmt(g_srvOnline));
        if (key == L"srv_uptime") return set(g_srvUptime < 0 ? L"-" : Clock(g_srvUptime + (GetTickCount() - g_srvUptimeAt) / 1000));
        if (key == L"srv_maps") return set(std::to_wstring(g_srvMaps.size()));
        if ((n = Index(key, L"srv_map", rest)) > 0)
        {
            auto v = g_srvMaps;
            std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
            if (static_cast<size_t>(n) > v.size()) return set(L"");
            return set(v[n - 1].first + L":  " + Fmt(v[n - 1].second));
        }

        // ----- map -----
        if (key == L"map_name")
        {
            for (const MapRange& m : g_maps) if (g_mapId >= m.from && g_mapId <= m.to) return set(m.name);
            return set(g_mapId < 0 ? L"-" : T("Map") + L" " + std::to_wstring(g_mapId));
        }

        // ----- party -----
        if (key == L"party_count") return set(std::to_wstring(g_party.size()));
        if (key == L"party_has") return set(g_party.empty() ? L"0" : L"1");
        if ((n = Index(key, L"party", rest)) > 0)
        {
            if (static_cast<size_t>(n) > g_party.size()) return set(rest == L"_hp" || rest == L"_mp" ? L"0" : L"");
            const Member& m = g_party[n - 1];
            static const char* classes[] = { "Adventurer", "Swordsman", "Archer", "Mage", "Martial Artist" };
            if (rest == L"_name") return set(m.name + (m.me ? L" (" + T("You") + L")" : L""));
            if (rest == L"_lvl") return set(T("lvl.") + L" " + std::to_wstring(m.level) + L"  " + T(classes[m.cls >= 0 && m.cls < 5 ? m.cls : 0]));
            if (rest == L"_hp") return set(std::to_wstring(m.hp));
            if (rest == L"_mp") return set(std::to_wstring(m.mp));
            if (rest == L"_state") return set(m.hp <= 0 ? T("down!") : std::to_wstring(m.hp) + L"%");
            return set(m.name);
        }

        // ----- boss -----
        if (key == L"boss_warn") return set(g_bossWarn);
        return Looks::Value(key, out);
    }
}
