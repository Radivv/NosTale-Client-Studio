#include "Collection.h"
#include "Tracker.h"
#include "Extras.h"
#include "Lang.h"
#include <ctime>
#include "../demo/Shared.h"
#include "../core/Utils/Logger.h"

#include <Windows.h>
#include <map>
#include <functional>
#include <set>
#include <vector>
#include <deque>
#include <memory>
#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "nlohmann/json.hpp"

using json = nlohmann::json;

namespace
{
    const char* kStats = ".\\RGStats.ini";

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

    bool ReadFile(const char* path, std::string& out)
    {
        HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (f == INVALID_HANDLE_VALUE) return false;
        const DWORD size = GetFileSize(f, nullptr);
        out.assign(size, '\0');
        DWORD got = 0;
        const BOOL ok = size == 0 || ::ReadFile(f, out.data(), size, &got, nullptr);
        CloseHandle(f);
        out.resize(got);
        return ok != FALSE;
    }

    // ---------- names from game files ----------
    struct ItemInfo { std::wstring name; long long price = 0; };
    std::map<int, ItemInfo> g_items;
    std::map<int, std::wstring> g_monsters, g_quests;

    // file: vnum<TAB>number<TAB>name  or  vnum<TAB>name
    void LoadTable(const char* path, int columns, const std::function<void(int, long long, std::wstring)>& add)
    {
        std::string text;
        if (!ReadFile(path, text)) { Logger::Log("[data] missing file %s", path); return; }
        size_t at = 0, n = 0;
        while (at < text.size())
        {
            size_t end = text.find('\n', at);
            if (end == std::string::npos) end = text.size();
            std::string line = text.substr(at, end - at);
            at = end + 1;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty() || line[0] == '#') continue;
            const size_t t1 = line.find('\t');
            if (t1 == std::string::npos) continue;
            const int vnum = atoi(line.c_str());
            long long num = 0;
            std::string name;
            if (columns == 3)
            {
                const size_t t2 = line.find('\t', t1 + 1);
                if (t2 == std::string::npos) continue;
                num = _atoi64(line.c_str() + t1 + 1);
                name = line.substr(t2 + 1);
            }
            else name = line.substr(t1 + 1);
            add(vnum, num, Utf8(name));
            n++;
        }
        Logger::Log("[data] %s: %u entries", path, static_cast<unsigned>(n));
    }

    // ---------- ja ----------
    long long g_myId = -1;
    int g_level = 0;

    // ---------- persistent counters (RGStats.ini) ----------
    struct Counters
    {
        long long kills = 0, bosses = 0, items = 0, gold = 0, exp = 0, lootValue = 0, records = 0;
    } g_total;
    std::map<int, long long> g_bestiary;    // monster vnum -> killed
    std::map<int, long long> g_bossKills;   // boss vnum -> defeated
    std::map<int, long long> g_picked;      // item vnum -> pieces picked up
    std::set<std::string> g_dirty;          // keys to save: "section/key"
    DWORD g_lastSave = 0;
    int g_lastKillVnum = 0;

    void MarkDirty(const char* section, const std::string& key) { g_dirty.insert(std::string(section) + "/" + key); }

    void LoadSection(const char* section, std::map<int, long long>& into)
    {
        std::vector<char> buf(512 * 1024);
        const DWORD n = GetPrivateProfileSectionA(section, buf.data(), static_cast<DWORD>(buf.size()), kStats);
        for (const char* p = buf.data(); p < buf.data() + n && *p; p += strlen(p) + 1)
        {
            const char* eq = strchr(p, '=');
            if (eq) into[atoi(p)] = _atoi64(eq + 1);
        }
    }

    long long IniLl(const char* section, const char* key)
    {
        char v[32] = {};
        GetPrivateProfileStringA(section, key, "0", v, sizeof(v), kStats);
        return _atoi64(v);
    }

    void Save(bool force)
    {
        const DWORD now = GetTickCount();
        if (!force && (g_dirty.empty() || now - g_lastSave < 15000)) return;
        g_lastSave = now;
        for (const std::string& k : g_dirty)
        {
            const size_t slash = k.find('/');
            const std::string section = k.substr(0, slash), key = k.substr(slash + 1);
            long long v = 0;
            if (section == "totals")
            {
                v = key == "kills" ? g_total.kills : key == "bosses" ? g_total.bosses : key == "items" ? g_total.items
                  : key == "gold" ? g_total.gold : key == "exp" ? g_total.exp : key == "loot_value" ? g_total.lootValue : g_total.records;
            }
            else if (section == "bestiary") v = g_bestiary[atoi(key.c_str())];
            else if (section == "boss_kills") v = g_bossKills[atoi(key.c_str())];
            else if (section == "collected") v = g_picked[atoi(key.c_str())];
            else continue;
            WritePrivateProfileStringA(section.c_str(), key.c_str(), std::to_string(v).c_str(), kStats);
        }
        g_dirty.clear();
    }

    // ---------- loot log (session) ----------
    struct Ground { int vnum = 0; long long amount = 1; };
    std::map<long long, Ground> g_ground;             // dropId -> what lies there
    struct Pick { int vnum; long long amount; };
    std::deque<Pick> g_loot;                          // last picked up
    std::map<int, long long> g_sessionLoot;           // vnum -> pieces this session
    long long g_lootCount = 0, g_lootValue = 0, g_lootGold = 0;

    // ---------- quests ----------
    struct Quest { int id = 0; int cur = 0; int max = 0; };
    std::vector<Quest> g_questList;

    // ---------- achievements ----------
    struct Ach
    {
        std::string id;
        std::wstring name, desc, reward;
        std::string type;           // kills, kill_vnum, bosses, boss_vnum, items, item_vnum, gold, exp, loot_value, level, kinds, records
        int vnum = 0;
        long long target = 1;
        long long progress = 0;
        bool done = false;
        bool fromServer = false;
        bool daily = false;         // daily task
        long long base = 0;         // daily: counter value at midnight
    };
    std::vector<Ach> g_ach;
    bool g_localAch = true;          // mode "local" or "both"
    std::wstring g_lastName, g_lastDesc, g_lastReward;
    int g_dailyDay = 0;
    time_t g_dailyResetAt = 0;       // from the server (rg_daily_reset); 0 = midnight

    std::wstring T(const char* utf8) { return Lang::TrUtf8(utf8); }

    int Today()
    {
        const time_t t = time(nullptr);
        tm lt{}; localtime_s(&lt, &t);
        return (lt.tm_year + 1900) * 10000 + (lt.tm_mon + 1) * 100 + lt.tm_mday;
    }
    int g_unlockedNow = 0;

    Ach* FindAch(const std::string& id)
    {
        for (Ach& a : g_ach) if (a.id == id) return &a;
        return nullptr;
    }

    void Unlock(Ach& a)
    {
        if (a.done) return;
        a.done = true;
        a.progress = std::max(a.progress, a.target);
        g_lastName = Lang::Tr(a.name); g_lastDesc = Lang::Tr(a.desc); g_lastReward = Lang::Tr(a.reward);
        g_unlockedNow++;
        if (!a.fromServer)
        {
            if (a.daily) WritePrivateProfileStringA("daily", ("done_" + a.id).c_str(), "1", kStats);
            else WritePrivateProfileStringA("achievements", a.id.c_str(), "1", kStats);
        }
        Logger::Log("[achievements] unlocked: %s", a.id.c_str());
        Extras::Toast((a.daily ? T("Daily task done: ") : T("Achievement: ")) + Lang::Tr(a.name));
        Tracker::RaiseEvent(a.daily ? "daily_done" : "achievement");
    }

    long long LocalProgress(const Ach& a)
    {
        auto get = [](const std::map<int, long long>& m, int k) { auto it = m.find(k); return it == m.end() ? 0LL : it->second; };
        if (a.type == "kills") return g_total.kills;
        if (a.type == "kill_vnum") return get(g_bestiary, a.vnum);
        if (a.type == "bosses") return g_total.bosses;
        if (a.type == "boss_vnum") return get(g_bossKills, a.vnum);
        if (a.type == "items") return g_total.items;
        if (a.type == "item_vnum") return get(g_picked, a.vnum);
        if (a.type == "gold") return g_total.gold;
        if (a.type == "exp") return g_total.exp;
        if (a.type == "loot_value") return g_total.lootValue;
        if (a.type == "level") return g_level;
        if (a.type == "kinds") return static_cast<long long>(g_bestiary.size());
        if (a.type == "records") return g_total.records;
        return 0;
    }

    void CheckAch()
    {
        if (!g_localAch) return;
        for (Ach& a : g_ach)
        {
            if (a.fromServer || a.done) continue;
            a.progress = std::max(0LL, std::min(LocalProgress(a) - (a.daily ? a.base : 0), a.target));
            if (a.progress >= a.target) Unlock(a);
        }
    }

    std::wstring JW(const json& o, const char* key)
    {
        return o.contains(key) && o[key].is_string() ? Utf8(o[key].get<std::string>()) : L"";
    }

    void LoadAchievements()
    {
        std::string text;
        if (!ReadFile(".\\RGData\\achievements.json", text)) { Logger::Log("[achievements] missing RGData\\achievements.json"); return; }
        try
        {
            const json doc = json::parse(text, nullptr, true, true);
            const std::string mode = doc.value("mode", std::string("local"));
            g_localAch = mode != "server";
            if (!g_localAch) { Logger::Log("[achievements] server mode - packets only"); return; }
            for (const char* listName : { "achievements", "daily" })
            {
            if (!doc.contains(listName) || !doc[listName].is_array()) continue;
            const bool daily = strcmp(listName, "daily") == 0;
            for (const json& o : doc[listName])
            {
                Ach a;
                a.id = o.value("id", std::string());
                if (a.id.empty()) continue;
                a.name = JW(o, "name"); a.desc = JW(o, "desc"); a.reward = JW(o, "reward");
                a.type = o.value("type", std::string("kills"));
                a.vnum = o.value("vnum", 0);
                a.target = std::max<long long>(1, o.value("target", 1LL));
                a.daily = daily;
                if (daily)
                {
                    a.done = GetPrivateProfileIntA("daily", ("done_" + a.id).c_str(), 0, kStats) != 0;
                    char v[32] = {};
                    GetPrivateProfileStringA("daily", ("base_" + a.id).c_str(), "0", v, sizeof(v), kStats);
                    a.base = _atoi64(v);
                }
                else a.done = GetPrivateProfileIntA("achievements", a.id.c_str(), 0, kStats) != 0;
                g_ach.push_back(a);
            }
            }
            Logger::Log("[achievements] loaded: %u (mode %s)", static_cast<unsigned>(g_ach.size()), mode.c_str());
        }
        catch (const std::exception& e) { Logger::Log("[achievements] JSON error: %s", e.what()); }
    }

    // new day: daily tasks start from zero
    void DailyRoll()
    {
        const int today = Today();
        if (g_dailyDay == today) return;
        g_dailyDay = today;
        if (GetPrivateProfileIntA("daily", "day", 0, kStats) == today) return;
        WritePrivateProfileStringA("daily", "day", std::to_string(today).c_str(), kStats);
        for (Ach& a : g_ach)
        {
            if (!a.daily || a.fromServer) continue;
            a.done = false; a.progress = 0;
            a.base = LocalProgress(a);
            WritePrivateProfileStringA("daily", ("base_" + a.id).c_str(), std::to_string(a.base).c_str(), kStats);
            WritePrivateProfileStringA("daily", ("done_" + a.id).c_str(), "0", kStats);
        }
    }

    // rest of the line from token number `from`
    std::string Rest(const std::string& text, int from)
    {
        size_t at = 0;
        for (int i = 0; i < from && at != std::string::npos; i++) { at = text.find(' ', at); if (at != std::string::npos) at++; }
        return at == std::string::npos ? "" : text.substr(at);
    }

    std::vector<std::string> SplitBar(const std::string& s)
    {
        std::vector<std::string> out;
        size_t at = 0;
        for (;;)
        {
            const size_t e = s.find('|', at);
            out.push_back(s.substr(at, e == std::string::npos ? std::string::npos : e - at));
            if (e == std::string::npos) break;
            at = e + 1;
        }
        return out;
    }

    // text from the server: "^" = space (in case the server cannot send spaces), cp1250
    std::wstring ServerText(std::string s)
    {
        for (char& c : s) if (c == '^') c = ' ';
        return RGShared::Wide(s);
    }

    void OnServerAch(const std::vector<std::string>& t, const std::string& text)
    {
        // rg_daily_* works like rg_ach_*, but goes to the daily tasks
        const bool daily = t[0].rfind("rg_daily", 0) == 0;
        std::string h = t[0];
        if (daily) h = "rg_ach" + h.substr(8);
        if (h == "rg_ach_reset" && t.size() > 1) { g_dailyResetAt = time(nullptr) + Ll(t, 1); return; }
        if (h == "rg_ach_clear")
        {
            g_ach.erase(std::remove_if(g_ach.begin(), g_ach.end(), [&](const Ach& a) { return a.fromServer && a.daily == daily; }), g_ach.end());
            return;
        }
        if (t.size() < 2) return;
        Ach* a = FindAch(t[1]);
        if (h == "rg_ach_def" && t.size() >= 4)
        {
            if (!a) { g_ach.push_back(Ach{}); a = &g_ach.back(); a->id = t[1]; }
            a->fromServer = true;
            a->daily = daily;
            a->done = false;
            a->target = std::max<long long>(1, Ll(t, 2));
            const auto parts = SplitBar(Rest(text, 3));
            a->name = ServerText(parts.size() > 0 ? parts[0] : t[1]);
            a->desc = parts.size() > 1 ? ServerText(parts[1]) : L"";
            a->reward = parts.size() > 2 ? ServerText(parts[2]) : L"";
        }
        else if (h == "rg_ach" && a && t.size() >= 3)
        {
            a->progress = std::min(Ll(t, 2), a->target);
            if (a->progress >= a->target && !a->done) Unlock(*a);
        }
        else if (h == "rg_ach_done" && a) Unlock(*a);
    }

    std::wstring NameOrNum(const std::wstring& name, const wchar_t* what, int vnum)
    {
        return name.empty() ? Lang::Tr(what) + L" " + std::to_wstring(vnum) : name;
    }

    std::vector<std::pair<int, long long>> Sorted(const std::map<int, long long>& m)
    {
        std::vector<std::pair<int, long long>> v(m.begin(), m.end());
        std::sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
        return v;
    }

    // "loot3" -> 3, "loot3_x" -> 3 (rest = "_x"), 0 when it does not match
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
}

namespace Collection
{
    std::wstring MonsterName(int vnum) { auto it = g_monsters.find(vnum); return it == g_monsters.end() ? L"" : it->second; }
    std::wstring ItemName(int vnum) { auto it = g_items.find(vnum); return it == g_items.end() ? L"" : it->second.name; }

    void LoadNames()
    {
        auto path = [](const char* file)
        {
            const std::string local = ".\\RGData\\" + Lang::Code() + "\\" + file;
            return GetFileAttributesA(local.c_str()) != INVALID_FILE_ATTRIBUTES ? local : std::string(".\\RGData\\") + file;
        };
        g_items.clear(); g_monsters.clear(); g_quests.clear();
        LoadTable(path("items.txt").c_str(), 3, [](int v, long long n, std::wstring s) { g_items[v] = { std::move(s), n }; });
        LoadTable(path("monsters.txt").c_str(), 3, [](int v, long long, std::wstring s) { g_monsters[v] = std::move(s); });
        LoadTable(path("quests.txt").c_str(), 2, [](int v, long long, std::wstring s) { g_quests[v] = std::move(s); });
    }

    void Init()
    {
        static bool done = false;
        if (done) return;
        done = true;
        LoadNames();

        g_total.kills = IniLl("totals", "kills");
        g_total.bosses = IniLl("totals", "bosses");
        g_total.items = IniLl("totals", "items");
        g_total.gold = IniLl("totals", "gold");
        g_total.exp = IniLl("totals", "exp");
        g_total.lootValue = IniLl("totals", "loot_value");
        g_total.records = IniLl("totals", "records");
        LoadSection("bestiary", g_bestiary);
        LoadSection("boss_kills", g_bossKills);
        LoadSection("collected", g_picked);
        LoadAchievements();
        DailyRoll();
        CheckAch();
        g_unlockedNow = 0;
    }

    void OnKill(int vnum)
    {
        g_total.kills++; MarkDirty("totals", "kills");
        if (vnum > 0) { g_bestiary[vnum]++; MarkDirty("bestiary", std::to_string(vnum)); g_lastKillVnum = vnum; }
        CheckAch();
    }

    void OnBoss(int vnum, bool newRecord)
    {
        g_total.bosses++; MarkDirty("totals", "bosses");
        if (vnum > 0) { g_bossKills[vnum]++; MarkDirty("boss_kills", std::to_string(vnum)); }
        if (newRecord) { g_total.records++; MarkDirty("totals", "records"); }
        CheckAch();
        Save(true);
    }

    void AddGold(long long v) { if (v > 0) { g_total.gold += v; MarkDirty("totals", "gold"); CheckAch(); } }
    void AddExp(long long v) { if (v > 0) { g_total.exp += v; MarkDirty("totals", "exp"); CheckAch(); } }

    void OnPacket(const std::string& text, bool isSend)
    {
        if (isSend) return;
        const auto t = Tokens(text);
        if (t.empty()) return;
        const std::string& h = t[0];

        if (h.rfind("rg_ach", 0) == 0 || h.rfind("rg_daily", 0) == 0) { OnServerAch(t, text); return; }
        if (h == "c_info" && t.size() > 6) g_myId = Ll(t, 6);
        else if (h == "at" && t.size() > 1 && g_myId < 0) g_myId = Ll(t, 1);
        else if (h == "c_map") g_ground.clear();
        else if (h == "lev" && t.size() > 1)
        {
            const int lvl = I(t, 1);
            if (lvl != g_level) { g_level = lvl; CheckAch(); }
        }
        // drop vnum id x y amount quest owner
        else if (h == "drop" && t.size() > 5) g_ground[Ll(t, 2)] = { I(t, 1), std::max(1LL, Ll(t, 5)) };
        // in 9 vnum id x y amount ...
        else if (h == "in" && t.size() > 6 && t[1] == "9") g_ground[Ll(t, 3)] = { I(t, 2), std::max(1LL, Ll(t, 6)) };
        // get type who dropId
        else if (h == "get" && t.size() > 3)
        {
            const long long who = Ll(t, 2), dropId = Ll(t, 3);
            auto it = g_ground.find(dropId);
            if (it == g_ground.end()) return;
            const Ground g = it->second;
            g_ground.erase(it);
            if (who != g_myId) return;
            if (g.vnum == 1046) { g_lootGold += g.amount; return; }   // gold is counted by the gold packet
            g_loot.push_back({ g.vnum, g.amount });
            while (g_loot.size() > 50) g_loot.pop_front();
            g_sessionLoot[g.vnum] += g.amount;
            g_lootCount += g.amount;
            auto info = g_items.find(g.vnum);
            const long long value = info == g_items.end() ? 0 : info->second.price * g.amount;
            g_lootValue += value;
            static const int rare = GetPrivateProfileIntA("mod", "rare_price", 50000, ".\\RGMod.ini");
            if (info != g_items.end() && info->second.price >= rare)
                Extras::Toast(T("Rare drop: ") + info->second.name + L" x" + std::to_wstring(g.amount));
            g_total.items += g.amount; MarkDirty("totals", "items");
            g_total.lootValue += value; MarkDirty("totals", "loot_value");
            g_picked[g.vnum] += g.amount; MarkDirty("collected", std::to_string(g.vnum));
            CheckAch();
        }
        // qstlist 5.id.id.type.cur.max.flag...  (each quest is a separate token)
        else if (h == "qstlist" || h == "qsti")
        {
            if (h == "qstlist") g_questList.clear();
            for (size_t i = 1; i < t.size(); i++)
            {
                std::vector<std::string> f;
                size_t at = 0;
                for (;;) { const size_t e = t[i].find('.', at); f.push_back(t[i].substr(at, e == std::string::npos ? std::string::npos : e - at)); if (e == std::string::npos) break; at = e + 1; }
                if (f.size() < 6) continue;
                Quest q{ atoi(f[1].c_str()), atoi(f[4].c_str()), atoi(f[5].c_str()) };
                auto it = std::find_if(g_questList.begin(), g_questList.end(), [&](const Quest& x) { return x.id == q.id; });
                if (it != g_questList.end()) *it = q; else g_questList.push_back(q);
            }
        }
    }

    void Tick()
    {
        Save(false);
        static DWORD lastRoll = 0;
        if (GetTickCount() - lastRoll > 30000) { lastRoll = GetTickCount(); DailyRoll(); CheckAch(); }
    }

    void Reset(const std::string& what)
    {
        if (what == "loot" || what == "all") { g_loot.clear(); g_sessionLoot.clear(); g_lootCount = g_lootValue = g_lootGold = 0; }
    }

    bool Value(const std::wstring& key, std::wstring& out)
    {
        auto set = [&](const std::wstring& v) { out = v; return true; };
        std::wstring rest;
        int n;

        // ----- drop -----
        if (key == L"loot_count") return set(Fmt(g_lootCount));
        if (key == L"loot_value") return set(Fmt(g_lootValue));
        if (key == L"loot_gold") return set(Fmt(g_lootGold));
        if (key == L"loot_kinds") return set(std::to_wstring(g_sessionLoot.size()));
        if (key == L"loot_total") return set(Fmt(g_total.items));
        if (key == L"loot_total_value") return set(Fmt(g_total.lootValue));
        if ((n = Index(key, L"loot_top", rest)) > 0)
        {
            const auto v = Sorted(g_sessionLoot);
            if (static_cast<size_t>(n) > v.size()) return set(L"-");
            return set(NameOrNum(ItemName(v[n - 1].first), L"item", v[n - 1].first) + L" – " + Fmt(v[n - 1].second) + L" " + T("pcs"));
        }
        if ((n = Index(key, L"loot", rest)) > 0 && rest.empty())
        {
            if (static_cast<size_t>(n) > g_loot.size()) return set(L"");
            const Pick& p = g_loot[g_loot.size() - n];
            return set(NameOrNum(ItemName(p.vnum), L"item", p.vnum) + L" x" + Fmt(p.amount));
        }

        // ----- quests -----
        if (key == L"quest_count") return set(std::to_wstring(g_questList.size()));
        if ((n = Index(key, L"quest", rest)) > 0)
        {
            if (static_cast<size_t>(n) > g_questList.size()) return set(rest == L"_bar" ? L"0" : L"");
            const Quest& q = g_questList[n - 1];
            auto it = g_quests.find(q.id);
            const std::wstring name = it == g_quests.end() ? T("Quest ") + std::to_wstring(q.id) : it->second;
            if (rest == L"_name") return set(name);
            if (rest == L"_bar") return set(std::to_wstring(q.max > 0 ? std::min(100, 100 * q.cur / q.max) : 0));
            if (rest == L"_prog") return set(q.max > 0 ? std::to_wstring(q.cur) + L"/" + std::to_wstring(q.max) : L"");
            return set(q.max > 0 ? name + L"  (" + std::to_wstring(q.cur) + L"/" + std::to_wstring(q.max) + L")" : name);
        }

        // ----- bestiary -----
        if (key.rfind(L"bestkills:", 0) == 0) { auto it = g_bestiary.find(_wtoi(key.c_str() + 10)); return set(Fmt(it == g_bestiary.end() ? 0 : it->second)); }
        if (key == L"best_kinds") return set(std::to_wstring(g_bestiary.size()));
        if (key == L"best_all") return set(std::to_wstring(g_monsters.size()));
        if (key == L"best_total") return set(Fmt(g_total.kills));
        if (key == L"best_bosses") return set(Fmt(g_total.bosses));
        if (key == L"best_last")
        {
            if (!g_lastKillVnum) return set(L"-");
            return set(NameOrNum(MonsterName(g_lastKillVnum), L"monster", g_lastKillVnum) + L" – " + Fmt(g_bestiary[g_lastKillVnum]));
        }
        if ((n = Index(key, L"best", rest)) > 0)
        {
            const auto v = Sorted(g_bestiary);
            if (static_cast<size_t>(n) > v.size()) return set(rest == L"_bar" ? L"0" : L"-");
            const std::wstring name = NameOrNum(MonsterName(v[n - 1].first), L"monster", v[n - 1].first);
            if (rest == L"_name") return set(name);
            if (rest == L"_count") return set(Fmt(v[n - 1].second));
            if (rest == L"_bar") return set(std::to_wstring(static_cast<int>(100 * v[n - 1].second / std::max(1LL, v[0].second))));
            return set(name + L" – " + Fmt(v[n - 1].second));
        }

        // ----- achievements / daily tasks -----
        std::vector<const Ach*> achList, dayList;
        for (const Ach& a : g_ach) (a.daily ? dayList : achList).push_back(&a);
        auto doneOf = [](const std::vector<const Ach*>& v) { int d = 0; for (const Ach* a : v) d += a->done; return d; };
        if (key == L"daily_total") return set(std::to_wstring(dayList.size()));
        if (key == L"daily_done") return set(std::to_wstring(doneOf(dayList)));
        if (key == L"daily_reset")
        {
            const time_t now = time(nullptr);
            time_t at = g_dailyResetAt;
            if (!at) { tm lt{}; localtime_s(&lt, &now); at = now + (86400 - (lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec)); }
            const long long s = std::max<long long>(0, at - now);
            wchar_t b[32]; swprintf(b, 32, L"%lld:%02lld:%02lld", s / 3600, (s / 60) % 60, s % 60);
            return set(b);
        }
        if (key == L"ach_total") return set(std::to_wstring(achList.size()));
        if (key == L"ach_done") return set(std::to_wstring(doneOf(achList)));
        if (key == L"ach_pct") return set(std::to_wstring(achList.empty() ? 0 : 100 * doneOf(achList) / static_cast<int>(achList.size())));
        if (key == L"ach_last_name") return set(g_lastName.empty() ? L"-" : g_lastName);
        if (key == L"ach_last_desc") return set(g_lastDesc);
        if (key == L"ach_last_reward") return set(g_lastReward.empty() ? L"" : T("Reward: ") + g_lastReward);
        const bool isDaily = (n = Index(key, L"daily", rest)) > 0;
        if (isDaily || (n = Index(key, L"ach", rest)) > 0)
        {
            const auto& list = isDaily ? dayList : achList;
            if (static_cast<size_t>(n) > list.size()) return set(rest == L"_bar" ? L"0" : L"");
            const Ach& a = *list[n - 1];
            const std::wstring prog = Fmt(a.progress) + L"/" + Fmt(a.target);
            const std::wstring name = Lang::Tr(a.name);
            if (rest == L"_name") return set(name);
            if (rest == L"_desc") return set(Lang::Tr(a.desc));
            if (rest == L"_reward") return set(Lang::Tr(a.reward));
            if (rest == L"_prog") return set(a.done ? T("earned") : prog);
            if (rest == L"_bar") return set(std::to_wstring(a.done ? 100 : static_cast<int>(100 * a.progress / a.target)));
            return set(a.done ? L"[+] " + name : L"[ ] " + name + L"  " + prog);
        }
        return Extras::Value(key, out);
    }
}
