#include "Looks.h"
#include "Lang.h"
#include "Tracker.h"
#include "Extras.h"
#include "Collection.h"
#include "Workshop.h"
#include "../demo/Shared.h"
#include "../core/Utils/Logger.h"
#include "../game/GameApi.h"

#include <Windows.h>
#include <map>
#include <vector>
#include <algorithm>
#include <ctime>
#include <cstdio>
#include <cmath>

namespace Gdiplus { using std::min; using std::max; }
#include <objidl.h>
#include <gdiplus.h>

#pragma warning(push, 0)
#include "nlohmann/json.hpp"
#pragma warning(pop)

using json = nlohmann::json;
using namespace RGShared;

namespace
{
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
    std::wstring T(const char* utf8) { return Lang::TrUtf8(utf8); }

    std::wstring Utf8(const std::string& s)
    {
        if (s.empty()) return L"";
        const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
        std::wstring w(n, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
        return w;
    }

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

    std::string DataPath(const char* file)
    {
        const std::string local = ".\\RGData\\" + Lang::Code() + "\\" + file;
        if (GetFileAttributesA(local.c_str()) != INVALID_FILE_ATTRIBUTES) return local;
        return std::string(".\\RGData\\") + file;
    }

    std::vector<std::string> Lines(const std::string& path)
    {
        std::string text;
        std::vector<std::string> out;
        if (!ReadAll(path, text)) { Logger::Log("[looks] missing file %s", path.c_str()); return out; }
        for (std::string l : Split(text, '\n'))
        {
            if (!l.empty() && l.back() == '\r') l.pop_back();
            if (!l.empty() && l[0] != '#') out.push_back(l);
        }
        return out;
    }

    long long g_myId = -1;

    // ---------- looks: lists ----------
    struct LookItem { int vnum; std::wstring name; };
    std::map<std::string, std::vector<LookItem>> g_lists;   // "wings" -> list without duplicates
    std::map<int, int> g_slotOf;                            // vnum -> slot (EquipmentSlot)

    const char* SourceOfSlot(int slot)
    {
        switch (slot)
        {
        case 16: return "wings"; case 13: return "suit"; case 14: return "chat"; case 15: return "wskin";
        case 9: return "mask"; case 2: return "hat"; case 0: return "weapon"; case 1: return "armor"; case 5: return "weapon2";
        case 10: return "fairy";
        default: return nullptr;
        }
    }

    // position in the eq packet's look list: hat.armor.weapon.weapon2.mask.fairy.suit.costumehat.weaponskin.wings
    int EqIndexOfSlot(int slot)
    {
        switch (slot)
        {
        case 2: return 0; case 1: return 1; case 0: return 2; case 5: return 3; case 9: return 4; case 10: return 5;
        case 13: return 6; case 14: return 7; case 15: return 8; case 16: return 9;
        default: return -1;
        }
    }

    int SlotOfName(const std::string& s)
    {
        if (s == "wings") return 16; if (s == "suit") return 13; if (s == "chat") return 14; if (s == "wskin") return 15;
        if (s == "mask") return 9; if (s == "hat") return 2; if (s == "weapon") return 0; if (s == "armor") return 1;
        if (s == "weapon2") return 5; if (s == "fairy") return 10;
        return -1;
    }

    // "Fairy Costume Wings (30 days)" -> "Fairy Costume Wings"
    std::wstring BaseName(const std::wstring& n)
    {
        const size_t p = n.rfind(L" (");
        return p != std::wstring::npos && n.back() == L')' ? n.substr(0, p) : n;
    }

    void LoadLooks()
    {
        g_lists.clear(); g_slotOf.clear();
        std::map<std::string, std::map<std::wstring, int>> seen;
        for (const std::string& l : Lines(DataPath("looks.txt")))
        {
            const auto f = Split(l, '\t');
            if (f.size() < 3) continue;
            const int slot = atoi(f[0].c_str()), vnum = atoi(f[1].c_str());
            g_slotOf[vnum] = slot;
            const char* src = SourceOfSlot(slot);
            if (!src) continue;
            const std::wstring name = BaseName(Utf8(f[2]));
            if (seen[src].count(name)) continue;
            seen[src][name] = vnum;
            g_lists[src].push_back({ vnum, name });
        }
        for (auto& [k, v] : g_lists) std::sort(v.begin(), v.end(), [](const LookItem& a, const LookItem& b) { return a.name < b.name; });
        Logger::Log("[looks] wings %u, suits %u, hats %u", static_cast<unsigned>(g_lists["wings"].size()),
            static_cast<unsigned>(g_lists["suit"].size()), static_cast<unsigned>(g_lists["chat"].size()));
    }

    // ---------- looks: eq packet ----------
    std::vector<std::string> g_myEq;      // last real eq of my character
    std::vector<std::string> g_preview;   // what the fitting room shows
    std::string g_lastInjected;
    std::map<int, int> g_tried;           // slot -> vnum (tried on)

    void InjectEq(const std::vector<std::string>& t)
    {
        std::string s;
        for (size_t i = 0; i < t.size(); i++) { if (i) s += ' '; s += t[i]; }
        g_lastInjected = s;
        Inject(s);
    }

    // ---------- my costumes (from the inventory) ----------
    std::vector<LookItem> g_mine;

    void RefreshMine()
    {
        std::vector<LookItem> now;
        std::map<int, bool> dup;
        for (int slot = 0; slot < 400; slot++)
        {
            const int v = Extras::InventoryVnum(0, slot);
            if (v <= 0 || dup[v]) continue;
            auto it = g_slotOf.find(v);
            if (it == g_slotOf.end() || (it->second < 13 && it->second != 2 && it->second != 9)) continue;
            dup[v] = true;
            std::wstring n = Collection::ItemName(v);
            if (n.empty()) n = std::to_wstring(v);
            now.push_back({ v, n });
        }
        g_mine = now;
    }

    // ---------- cinema ----------
    bool g_cinema = false, g_hideUi = false;
    float g_cinemaSpeed = 0.15f;
    DWORD g_cinemaLast = 0;
    std::vector<TLBSWidget*> g_hidden;
    TLBSWidget* g_root = nullptr;

    std::string ClassOf(const TLBSWidget* w)
    {
        if (!w || IsBadReadPtr(w, 4)) return "";
        const uintptr_t vt = w->vTable;
        if (!vt || IsBadReadPtr(reinterpret_cast<const void*>(vt - 0x2C), 4)) return "";
        const auto* name = *reinterpret_cast<const uint8_t* const*>(vt - 0x2C);
        if (!name || IsBadReadPtr(name, 1) || IsBadReadPtr(name, name[0] + 1u)) return "";
        return std::string(reinterpret_cast<const char*>(name + 1), name[0]);
    }

    void HideUi(bool hide)
    {
        if (hide)
        {
            if (!g_root || !g_root->childrenList || !g_root->childrenList->list) return;
            g_hidden.clear();
            for (uint32_t i = 0; i < g_root->childrenList->count; i++)
            {
                TLBSWidget* c = g_root->childrenList->list[i];
                if (!c || IsBadReadPtr(c, sizeof(TLBSWidget)) || !c->isVisible) continue;
                const std::string cls = ClassOf(c);
                // the game world stays: only windows and bars are hidden
                if (cls.find("Map") != std::string::npos || cls.find("Scene") != std::string::npos || cls.find("World") != std::string::npos) continue;
                c->isVisible = false;
                g_hidden.push_back(c);
            }
        }
        else
        {
            for (TLBSWidget* c : g_hidden) if (c && !IsBadReadPtr(c, sizeof(TLBSWidget))) c->isVisible = true;
            g_hidden.clear();
        }
    }

    // ---------- fog by time of day ----------
    bool g_dayNight = false;
    int g_serverFog[3] = { -1, -1, -1 };
    struct Key { int minute; int r, g, b; };   // r < 0 = the map's default colour

    void ApplyDayNight()
    {
        if (g_serverFog[0] >= 0) { SetFog(g_serverFog[0], g_serverFog[1], g_serverFog[2]); return; }
        if (!g_dayNight) return;
        int dr = 0, dg = 0, db = 0;
        if (!FogDefault(dr, dg, db)) return;
        const Key keys[] = {
            { 0, 18, 22, 60 }, { 270, 26, 30, 72 }, { 390, 225, 150, 150 }, { 480, -1, 0, 0 },
            { 1020, -1, 0, 0 }, { 1110, 240, 140, 80 }, { 1200, 70, 50, 110 }, { 1290, 22, 26, 66 }, { 1440, 18, 22, 60 } };
        SYSTEMTIME st; GetLocalTime(&st);
        const int m = st.wHour * 60 + st.wMinute;
        for (size_t i = 0; i + 1 < sizeof(keys) / sizeof(keys[0]); i++)
        {
            const Key& a = keys[i]; const Key& b = keys[i + 1];
            if (m < a.minute || m >= b.minute) continue;
            const double t = static_cast<double>(m - a.minute) / (b.minute - a.minute);
            auto col = [&](const Key& k, int c) { return k.r < 0 ? (c == 0 ? dr : c == 1 ? dg : db) : (c == 0 ? k.r : c == 1 ? k.g : k.b); };
            int rgb[3];
            for (int c = 0; c < 3; c++) rgb[c] = static_cast<int>(col(a, c) + (col(b, c) - col(a, c)) * t);
            SetFog(rgb[0], rgb[1], rgb[2]);
            return;
        }
    }

    // ---------- themes ----------
    std::string g_theme;
    std::map<std::string, std::string> g_themeColors;
    std::wstring g_themeTitle;
    bool g_themeSnow = false;

    std::string Lower(std::string s) { for (char& c : s) c = static_cast<char>(tolower(static_cast<unsigned char>(c))); return s; }

    void LoadTheme(const std::string& name)
    {
        g_themeColors.clear(); g_themeTitle.clear(); g_themeSnow = false;
        g_theme = name;
        if (name.empty()) return;
        std::string text;
        if (!ReadAll(".\\RGData\\themes.json", text)) return;
        json doc = json::parse(text, nullptr, false, true);
        if (doc.is_discarded() || !doc.contains(name) || !doc[name].is_object()) { g_theme.clear(); return; }
        const json& t = doc[name];
        if (t.contains("colors") && t["colors"].is_object())
            for (auto& [k, v] : t["colors"].items()) if (v.is_string()) g_themeColors[Lower(k)] = v.get<std::string>();
        g_themeTitle = Utf8(t.value("titlePrefix", std::string()));
        g_themeSnow = t.value("snow", false);
    }

    // ---------- polls ----------
    struct Poll
    {
        std::string id;
        std::wstring question;
        std::vector<std::wstring> options;
        std::vector<int> pct;
        long long votes = -1;
        time_t endAt = 0;
        int voted = 0;
        bool ended = false;
        int winner = 0;
    } g_poll;

    // ---------- monster encyclopedia ----------
    struct MonsterInfo { int vnum; int level; std::wstring name; std::vector<std::array<int, 3>> drops; };
    std::vector<MonsterInfo> g_monsters;   // order = the dropdown list (alphabetical)

    void LoadMonsters()
    {
        g_monsters.clear();
        std::map<int, std::pair<int, std::string>> info;
        for (const std::string& l : Lines(".\\RGData\\monster_info.txt"))
        {
            const auto f = Split(l, '\t');
            if (f.size() >= 2) info[atoi(f[0].c_str())] = { atoi(f[1].c_str()), f.size() > 2 ? f[2] : "" };
        }
        std::map<std::wstring, bool> seen;
        for (const auto& [vnum, d] : info)
        {
            std::wstring name = Collection::MonsterName(vnum);
            if (name.empty()) continue;
            const std::wstring key = name + L" (" + std::to_wstring(d.first) + L")";
            if (seen[key]) continue;
            seen[key] = true;
            MonsterInfo m{ vnum, d.first, key, {} };
            for (const std::string& x : Split(d.second, ';'))
            {
                const auto p = Split(x, ':');
                if (p.size() == 3) m.drops.push_back({ atoi(p[0].c_str()), atoi(p[1].c_str()), atoi(p[2].c_str()) });
            }
            std::sort(m.drops.begin(), m.drops.end(), [](const auto& a, const auto& b) { return a[1] > b[1]; });
            g_monsters.push_back(m);
        }
        std::sort(g_monsters.begin(), g_monsters.end(), [](const MonsterInfo& a, const MonsterInfo& b) { return a.name < b.name; });
    }

    // ---------- item description under the mouse ----------
    json g_desc;                    // RGData\descriptions.json
    int g_hoverVnum = -1;
    DWORD g_hoverAt = 0;

    const TLBSWidget* HitTest(const TLBSWidget* w, int mx, int my, int ox, int oy, int depth)
    {
        if (!w || depth > 24 || IsBadReadPtr(w, sizeof(TLBSWidget)) || !w->isVisible) return nullptr;
        const int left = ox + w->rect.left, top = oy + w->rect.top;
        const bool inside = mx >= left && mx < ox + w->rect.right && my >= top && my < oy + w->rect.bottom;
        if (depth > 0 && !inside) return nullptr;
        const auto* list = w->childrenList;
        if (list && !IsBadReadPtr(list, 0x10) && list->list && list->count < 4096 && !IsBadReadPtr(list->list, list->count * 4))
            for (int i = static_cast<int>(list->count) - 1; i >= 0; i--)
                if (const TLBSWidget* hit = HitTest(list->list[i], mx, my, left, top, depth + 1)) return hit;
        return depth > 0 && inside ? w : nullptr;
    }

    void UpdateHover(TLBSWidget* root, int mx, int my)
    {
        g_hoverVnum = -1;
        if (!g_desc.is_object() || g_desc.empty() || !root) return;
        const TLBSWidget* hit = HitTest(root, mx, my, 0, 0, 0);
        if (!hit) return;
        const std::string cls = ClassOf(hit);
        if (cls.find("Icon") == std::string::npos) return;
        const auto* bytes = reinterpret_cast<const uint8_t*>(hit);
        if (IsBadReadPtr(bytes + 0xB4, 8)) return;
        const uint8_t kind = bytes[0xB4];
        const int16_t tab = *reinterpret_cast<const int16_t*>(bytes + 0xB6);
        const int16_t index = *reinterpret_cast<const int16_t*>(bytes + 0xB8);
        if (kind != 2) return;
        const int vnum = Extras::InventoryVnum(tab, index);
        if (vnum > 0 && g_desc.contains(std::to_string(vnum))) g_hoverVnum = vnum;
    }

    std::wstring DescField(const char* field, int line = -1)
    {
        if (g_hoverVnum < 0) return L"";
        const json& d = g_desc[std::to_string(g_hoverVnum)];
        if (line >= 0)
        {
            if (!d.contains("lines") || !d["lines"].is_array() || line >= static_cast<int>(d["lines"].size())) return L"";
            return Lang::Tr(Utf8(d["lines"][line].get<std::string>()));
        }
        if (strcmp(field, "title") == 0)
        {
            std::wstring t = d.contains("title") ? Utf8(d["title"].get<std::string>()) : Collection::ItemName(g_hoverVnum);
            return Lang::Tr(t);
        }
        return d.contains(field) && d[field].is_string() ? Lang::Tr(Utf8(d[field].get<std::string>())) : L"";
    }

    // ---------- weekly calendar ----------
    // day 1..7 (Mon..Sun) -> "Name: 10:00, 14:00 · Other: 20:00"
    std::wstring WeekLine(int day)
    {
        std::string text;
        if (!ReadAll(".\\RGData\\events.json", text)) return L"";
        json doc = json::parse(text, nullptr, false, true);
        if (doc.is_discarded() || !doc.contains("events")) return L"";
        std::wstring out;
        for (const json& e : doc["events"])
        {
            if (e.contains("days") && e["days"].is_array() && !e["days"].empty())
            {
                bool ok = false;
                for (const json& d : e["days"]) if (d.is_number() && d.get<int>() == day) ok = true;
                if (!ok) continue;
            }
            std::wstring times;
            if (e.contains("times")) for (const json& t : e["times"]) if (t.is_string()) { if (!times.empty()) times += L", "; times += Utf8(t.get<std::string>()); }
            if (!out.empty()) out += L"  ·  ";
            out += Lang::Tr(Utf8(e.value("name", std::string("Event")))) + L": " + times;
        }
        return out.empty() ? T("no events") : out;
    }

    // ---------- screenshot ----------
    ULONG_PTR g_gdiplus = 0;

    bool PngEncoder(CLSID& clsid)
    {
        UINT num = 0, size = 0;
        Gdiplus::GetImageEncodersSize(&num, &size);
        if (!size) return false;
        std::vector<uint8_t> buf(size);
        auto* codecs = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
        Gdiplus::GetImageEncoders(num, size, codecs);
        for (UINT i = 0; i < num; i++) if (wcscmp(codecs[i].MimeType, L"image/png") == 0) { clsid = codecs[i].Clsid; return true; }
        return false;
    }

    HWND GameWindow()
    {
        HWND fg = GetForegroundWindow();
        DWORD pid = 0;
        GetWindowThreadProcessId(fg, &pid);
        if (pid == GetCurrentProcessId()) return fg;
        struct Find { HWND hwnd = nullptr; } f;
        EnumWindows([](HWND h, LPARAM p) -> BOOL
        {
            DWORD id = 0; GetWindowThreadProcessId(h, &id);
            if (id == GetCurrentProcessId() && IsWindowVisible(h)) { reinterpret_cast<Find*>(p)->hwnd = h; return FALSE; }
            return TRUE;
        }, reinterpret_cast<LPARAM>(&f));
        return f.hwnd;
    }
}

namespace Looks
{
    void Init()
    {
        static bool done = false;
        if (done) return;
        done = true;
        LoadLooks();
        LoadMonsters();
        std::string text;
        if (ReadAll(".\\RGData\\descriptions.json", text)) { g_desc = json::parse(text, nullptr, false, true); if (g_desc.is_discarded()) g_desc = json(); }
        char theme[32] = {};
        GetPrivateProfileStringA("mod", "theme", "", theme, sizeof(theme), ".\\RGMod.ini");
        LoadTheme(theme);
        g_dayNight = GetPrivateProfileIntA("mod", "daynight", 0, ".\\RGMod.ini") != 0;
        Gdiplus::GdiplusStartupInput in;
        Gdiplus::GdiplusStartup(&g_gdiplus, &in, nullptr);
    }

    std::vector<std::wstring> ListNames(const std::string& source)
    {
        std::vector<std::wstring> out;
        if (source == "monsters") { for (const MonsterInfo& m : g_monsters) out.push_back(m.name); return out; }
        if (source == "my_costumes") { for (const LookItem& i : g_mine) out.push_back(i.name); return out; }
        auto it = g_lists.find(source);
        if (it != g_lists.end()) for (const LookItem& i : it->second) out.push_back(i.name);
        return out;
    }

    bool ListIsDynamic(const std::string& source) { return source == "my_costumes"; }

    void TryOn(const std::string& slotName, int vnum)
    {
        if (g_myEq.size() < 8) { Extras::Toast(T("Enter a map so the mod can learn your look")); return; }
        const int slot = slotName == "auto" ? (g_slotOf.count(vnum) ? g_slotOf[vnum] : -1) : SlotOfName(slotName);
        const int idx = EqIndexOfSlot(slot);
        if (g_preview.empty()) g_preview = g_myEq;
        auto parts = Split(g_preview[7], '.');
        if (idx < 0 || idx >= static_cast<int>(parts.size()))
        {
            Extras::Toast(T("This game version has no such appearance slot"));
            Logger::Log("[looks] eq has %u fields, needs %d", static_cast<unsigned>(parts.size()), idx);
            return;
        }
        parts[idx] = std::to_string(vnum);
        std::string joined;
        for (size_t i = 0; i < parts.size(); i++) { if (i) joined += '.'; joined += parts[i]; }
        g_preview[7] = joined;
        g_tried[slot] = vnum;
        InjectEq(g_preview);
    }

    void TryOnReset()
    {
        g_preview.clear(); g_tried.clear();
        if (g_myEq.size() >= 8) InjectEq(g_myEq);
    }

    void Wear(int vnum)
    {
        for (int slot = 0; slot < 400; slot++)
            if (Extras::InventoryVnum(0, slot) == vnum) { SendToServer("wear " + std::to_string(slot) + " 0"); return; }
        Extras::Toast(T("You don't have this in your backpack"));
    }

    void Cinema(bool on, float speed, bool hideUi)
    {
        if (on == g_cinema) return;
        g_cinema = on;
        g_cinemaSpeed = speed;
        g_cinemaLast = GetTickCount();
        if (on) { g_hideUi = hideUi; if (hideUi) HideUi(true); Extras::Toast(T("Cinema mode: Ctrl+K ends")); }
        else { if (g_hideUi) HideUi(false); g_hideUi = false; }
    }

    void ToggleCinema(float speed, bool hideUi) { Cinema(!g_cinema, speed, hideUi); }

    void SetDayNight(bool on)
    {
        g_dayNight = on;
        WritePrivateProfileStringA("mod", "daynight", on ? "1" : "0", ".\\RGMod.ini");
        if (on) ApplyDayNight(); else SetFog(-1, -1, -1);
    }
    bool DayNight() { return g_dayNight; }

    void SetTheme(const std::string& name)
    {
        LoadTheme(name);
        WritePrivateProfileStringA("mod", "theme", g_theme.c_str(), ".\\RGMod.ini");
    }
    const std::string& Theme() { return g_theme; }
    std::string ThemeColor(const std::string& color)
    {
        if (g_themeColors.empty()) return color;
        auto it = g_themeColors.find(Lower(color));
        return it == g_themeColors.end() ? color : it->second;
    }
    std::wstring ThemeTitle(const std::wstring& title) { return g_themeTitle.empty() ? title : g_themeTitle + title; }
    bool ThemeSnow() { return g_themeSnow; }

    void PollVote(int option)
    {
        if (g_poll.id.empty() || g_poll.ended) return;
        if (option < 1 || option > static_cast<int>(g_poll.options.size())) return;
        g_poll.voted = option;
        SendToServer("rg_poll_vote " + g_poll.id + " " + std::to_string(option));
        Extras::Toast(T("Your vote: ") + g_poll.options[option - 1]);
    }

    void Screenshot()
    {
        HWND hwnd = GameWindow();
        if (!hwnd) return;
        RECT rc; GetClientRect(hwnd, &rc);
        POINT tl{ 0, 0 }; ClientToScreen(hwnd, &tl);
        const int w = rc.right - rc.left, h = rc.bottom - rc.top;
        if (w <= 0 || h <= 0) return;
        HDC screen = GetDC(nullptr);
        HDC mem = CreateCompatibleDC(screen);
        HBITMAP bmp = CreateCompatibleBitmap(screen, w, h);
        HGDIOBJ old = SelectObject(mem, bmp);
        BitBlt(mem, 0, 0, w, h, screen, tl.x, tl.y, SRCCOPY | CAPTUREBLT);
        {
            Gdiplus::Graphics g(mem);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
            // logo: RGData\logo.png, or the server name from RGMod.ini when missing
            Gdiplus::Image logo(L".\\RGData\\logo.png");
            int bottom = h - 14;
            if (logo.GetLastStatus() == Gdiplus::Ok && logo.GetWidth() > 0)
            {
                const int lw = std::min<int>(logo.GetWidth(), w / 4), lh = static_cast<int>(logo.GetHeight() * (static_cast<double>(lw) / logo.GetWidth()));
                g.DrawImage(&logo, w - lw - 14, bottom - lh - 20, lw, lh);
            }
            char name[64] = {};
            GetPrivateProfileStringA("mod", "server_name", "RG.LAB", name, sizeof(name), ".\\RGMod.ini");
            SYSTEMTIME st; GetLocalTime(&st);
            wchar_t line[160];
            swprintf(line, 160, L"%ls   %02d.%02d.%04d %02d:%02d", Wide(name).c_str(), st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute);
            Gdiplus::Font font(L"Arial", 13, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
            Gdiplus::RectF box;
            g.MeasureString(line, -1, &font, Gdiplus::PointF(0, 0), &box);
            const float x = w - box.Width - 14, y = static_cast<float>(bottom) - box.Height;
            Gdiplus::SolidBrush shadow(Gdiplus::Color(200, 0, 0, 0)), gold(Gdiplus::Color(255, 230, 195, 74));
            g.DrawString(line, -1, &font, Gdiplus::PointF(x + 1, y + 1), &shadow);
            g.DrawString(line, -1, &font, Gdiplus::PointF(x, y), &gold);
        }
        CreateDirectoryA(".\\Screenshots", nullptr);
        SYSTEMTIME st; GetLocalTime(&st);
        wchar_t path[MAX_PATH];
        swprintf(path, MAX_PATH, L".\\Screenshots\\RG_%04d%02d%02d_%02d%02d%02d.png", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        CLSID png;
        bool ok = false;
        if (PngEncoder(png)) { Gdiplus::Bitmap out(bmp, nullptr); ok = out.Save(path, &png, nullptr) == Gdiplus::Ok; }
        SelectObject(mem, old); DeleteObject(bmp); DeleteDC(mem); ReleaseDC(nullptr, screen);
        Extras::Toast(ok ? T("Screenshot saved in the Screenshots folder") : T("Could not save the screenshot"));
        Logger::Log("[screenshot] %ls -> %d", path, ok);
    }

    void OnPacket(const std::string& text, bool isSend)
    {
        if (isSend) return;
        const auto t = Split(text, ' ');
        if (t.empty()) return;
        const std::string& h = t[0];
        if (h == "c_info" && t.size() > 6) g_myId = Ll(t, 6);
        else if (h == "eq" && t.size() > 8 && Ll(t, 1) == g_myId && text != g_lastInjected)
        {
            g_myEq = t;
            if (!g_preview.empty())
            {
                // the game sent a new look - re-apply the tried-on items
                g_preview = g_myEq;
                const auto tried = g_tried;
                g_tried.clear();
                for (const auto& [slot, vnum] : tried)
                {
                    const char* src = SourceOfSlot(slot);
                    if (src) TryOn(src, vnum);
                }
            }
        }
        else if (h == "rg_fog" && t.size() > 3) { g_serverFog[0] = I(t, 1); g_serverFog[1] = I(t, 2); g_serverFog[2] = I(t, 3); ApplyDayNight(); }
        else if (h == "rg_fog_off") { g_serverFog[0] = -1; if (g_dayNight) ApplyDayNight(); else SetFog(-1, -1, -1); }
        // rg_poll <id> <seconds> <question>|<answer1>|<answer2>...
        else if (h == "rg_poll" && t.size() > 3)
        {
            g_poll = Poll{};
            g_poll.id = t[1];
            const long long sec = Ll(t, 2);
            g_poll.endAt = sec > 0 ? time(nullptr) + sec : 0;
            std::string rest;
            size_t at = 0;
            for (int i = 0; i < 3 && at != std::string::npos; i++) { at = text.find(' ', at); if (at != std::string::npos) at++; }
            if (at != std::string::npos) rest = text.substr(at);
            for (char& c : rest) if (c == '^') c = ' ';
            const auto parts = Split(rest, '|');
            g_poll.question = Wide(parts[0]);
            for (size_t i = 1; i < parts.size() && i <= 6; i++) { g_poll.options.push_back(Wide(parts[i])); g_poll.pct.push_back(0); }
            Tracker::RaiseEvent("poll");
        }
        // rg_poll_result <id> <votes> <pct1> <pct2> ...
        else if (h == "rg_poll_result" && t.size() > 2 && t[1] == g_poll.id)
        {
            g_poll.votes = Ll(t, 2);
            for (size_t i = 0; i < g_poll.pct.size(); i++) g_poll.pct[i] = I(t, 3 + i);
        }
        // rg_poll_end <id> [winner]
        else if (h == "rg_poll_end" && t.size() > 1 && t[1] == g_poll.id)
        {
            g_poll.ended = true;
            g_poll.winner = I(t, 2);
            if (g_poll.winner > 0 && g_poll.winner <= static_cast<int>(g_poll.options.size()))
                Extras::Toast(T("Winner: ") + g_poll.options[g_poll.winner - 1]);
        }
    }

    void Tick(TLBSWidget* root, int mouseX, int mouseY)
    {
        g_root = root;
        const DWORD now = GetTickCount();
        if (g_cinema)
        {
            const float dt = (now - g_cinemaLast) / 1000.0f;
            g_cinemaLast = now;
            if (dt > 0 && dt < 0.5f) GameApi::CameraRotate(g_cinemaSpeed * dt);
        }
        static DWORD lastFog = 0;
        if (now - lastFog > 10000) { lastFog = now; ApplyDayNight(); }
        static DWORD lastMine = 0;
        if (now - lastMine > 2000) { lastMine = now; RefreshMine(); }
        static DWORD lastHover = 0;
        if (now - lastHover > 120) { lastHover = now; UpdateHover(root, mouseX, mouseY); }
        if (g_poll.endAt && !g_poll.ended && time(nullptr) >= g_poll.endAt) g_poll.ended = true;
    }

    bool Value(const std::wstring& key, std::wstring& out)
    {
        auto set = [&](const std::wstring& v) { out = v; return true; };

        // ----- lists: look_<source>_<vnum|name>:<index> -----
        if (key.rfind(L"look_", 0) == 0)
        {
            const size_t colon = key.find(L':');
            if (colon == std::wstring::npos) return false;
            const std::string left = Narrow(key.substr(5, colon - 5));
            const int idx = _wtoi(key.c_str() + colon + 1);
            const size_t us = left.rfind('_');
            if (us == std::string::npos) return false;
            const std::string src = left.substr(0, us), field = left.substr(us + 1);
            const std::vector<LookItem>* list = src == "mine" ? &g_mine : (g_lists.count(src) ? &g_lists[src] : nullptr);
            if (!list || idx < 0 || idx >= static_cast<int>(list->size())) return set(field == "vnum" ? L"0" : L"-");
            const LookItem& i = (*list)[idx];
            return set(field == "vnum" ? std::to_wstring(i.vnum) : i.name);
        }
        if (key == L"look_count_mine") return set(std::to_wstring(g_mine.size()));
        if (key == L"look_tried")
        {
            if (g_tried.empty()) return set(T("nothing – this is your real look"));
            std::wstring s;
            for (const auto& [slot, vnum] : g_tried) { if (!s.empty()) s += L", "; std::wstring n = Collection::ItemName(vnum); s += n.empty() ? std::to_wstring(vnum) : BaseName(n); }
            return set(s);
        }
        if (key == L"cinema") return set(g_cinema ? L"1" : L"0");
        if (key == L"daynight") return set(g_dayNight ? T("on") : T("off"));
        if (key == L"theme") return set(g_theme.empty() ? T("default") : Wide(g_theme));

        // ----- encyclopedia: mon_<field>:<index> -----
        if (key.rfind(L"mon_", 0) == 0)
        {
            const size_t colon = key.find(L':');
            if (colon == std::wstring::npos) return false;
            const std::wstring field = key.substr(4, colon - 4);
            const int idx = _wtoi(key.c_str() + colon + 1);
            if (idx < 0 || idx >= static_cast<int>(g_monsters.size())) return set(L"-");
            const MonsterInfo& m = g_monsters[idx];
            if (field == L"name") return set(m.name);
            if (field == L"level") return set(std::to_wstring(m.level));
            if (field == L"vnum") return set(std::to_wstring(m.vnum));
            if (field == L"kills") { std::wstring v; Tracker::Value(L"bestkills:" + std::to_wstring(m.vnum), v); return set(v.empty() ? L"0" : v); }
            if (field == L"drops") return set(std::to_wstring(m.drops.size()));
            if (field.rfind(L"drop", 0) == 0)
            {
                const int n = _wtoi(field.c_str() + 4);
                if (n < 1 || n > static_cast<int>(m.drops.size())) return set(n == 1 ? T("no drops in game files") : L"");
                const auto& d = m.drops[n - 1];
                std::wstring name = Collection::ItemName(d[0]);
                if (name.empty()) name = T("item") + L" " + std::to_wstring(d[0]);
                wchar_t b[64]; swprintf(b, 64, L"  %.3g%%  x%d", d[1] / 1000.0, d[2]);
                return set(name + b);
            }
            return false;
        }
        if (key == L"mon_total") return set(std::to_wstring(g_monsters.size()));

        // ----- item description under the mouse -----
        if (key == L"hover_has") return set(g_hoverVnum > 0 ? L"1" : L"0");
        if (key == L"hover_title") return set(DescField("title"));
        if (key.rfind(L"hover_line", 0) == 0) return set(DescField("", _wtoi(key.c_str() + 10) - 1));
        if (key == L"hover_count") { std::wstring v; Tracker::Value(L"inv_count:" + std::to_wstring(g_hoverVnum), v); return set(v); }

        // ----- weekly calendar -----
        if (key.rfind(L"week_", 0) == 0 && key.size() == 6 && iswdigit(key[5])) return set(WeekLine(key[5] - L'0'));
        if (key == L"week_today")
        {
            SYSTEMTIME st; GetLocalTime(&st);
            static const char* names[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
            return set(T("Today: ") + T(names[st.wDayOfWeek]));
        }

        // ----- poll -----
        if (key == L"poll_has") return set(g_poll.id.empty() ? L"0" : L"1");
        if (key == L"poll_q") return set(g_poll.id.empty() ? T("No poll") : g_poll.question);
        if (key == L"poll_votes") return set(g_poll.votes < 0 ? L"-" : std::to_wstring(g_poll.votes));
        if (key == L"poll_state")
        {
            if (g_poll.id.empty()) return set(L"");
            if (g_poll.ended) return set(T("Closed"));
            std::wstring s = g_poll.voted ? T("Vote cast") : T("Vote!");
            if (g_poll.endAt)
            {
                const long long left = std::max<long long>(0, g_poll.endAt - time(nullptr));
                wchar_t b[32]; swprintf(b, 32, L"  (%lld:%02lld)", left / 60, left % 60);
                s += b;
            }
            return set(s);
        }
        if (key.rfind(L"poll_opt", 0) == 0 || key.rfind(L"poll_pct", 0) == 0 || key.rfind(L"poll_bar", 0) == 0)
        {
            const int n = _wtoi(key.c_str() + 8);
            if (n < 1 || n > static_cast<int>(g_poll.options.size())) return set(key[5] == L'b' ? L"0" : L"");
            if (key[5] == L'o') return set((g_poll.voted == n ? L"> " : L"") + g_poll.options[n - 1]);
            if (key[5] == L'b') return set(std::to_wstring(g_poll.pct[n - 1]));
            return set(std::to_wstring(g_poll.pct[n - 1]) + L"%");
        }
        return Workshop::Value(key, out);
    }
}
