#include "Workshop.h"
#include "Lang.h"
#include "Tracker.h"
#include "Extras.h"
#include "Collection.h"
#include "../demo/Shared.h"
#include "../core/Utils/Logger.h"

#include <Windows.h>
#include <deque>
#include <vector>
#include <algorithm>
#include <cstdlib>

using namespace RGShared;

namespace
{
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
    int I(const std::vector<std::string>& t, size_t i) { return i < t.size() ? atoi(t[i].c_str()) : 0; }
    long long Ll(const std::vector<std::string>& t, size_t i) { return i < t.size() ? _atoi64(t[i].c_str()) : 0; }
    std::wstring T(const char* utf8) { return Lang::TrUtf8(utf8); }

    std::string Rest(const std::string& text, int from)
    {
        size_t at = 0;
        for (int i = 0; i < from && at != std::string::npos; i++) { at = text.find(' ', at); if (at != std::string::npos) at++; }
        std::string r = at == std::string::npos ? "" : text.substr(at);
        for (char& c : r) if (c == '^') c = ' ';
        return r;
    }

    std::wstring Fmt(long long v)
    {
        std::wstring s = std::to_wstring(v < 0 ? -v : v), out;
        int n = 0;
        for (auto it = s.rbegin(); it != s.rend(); ++it) { if (n && n % 3 == 0) out.insert(out.begin(), L' '); out.insert(out.begin(), *it); n++; }
        return v < 0 ? L"-" + out : out;
    }

    std::wstring ItemName(int vnum)
    {
        std::wstring n = Collection::ItemName(vnum);
        return n.empty() ? T("item") + L" " + std::to_wstring(vnum) : n;
    }

    // ---------- upgrade manager ----------
    std::deque<std::wstring> g_upmLog;
    std::wstring g_upmSummary;

    // ---------- SP perfection ----------
    struct Spp { bool has = false; int slot = -1, level = 0, max = 0, chance = 0, stones = 0, atk = 0, def = 0, elem = 0, hp = 0; std::wstring last; } g_spp;

    // ---------- wheels: betting and wheel of fortune ----------
    struct Wheel
    {
        std::vector<std::wstring> items;
        bool fromServer = false;
        bool spinning = false;
        DWORD start = 0;
        int final = 0, highlight = 0;
        std::wstring text, state;
        const char* doneEvent = "";
    };
    const DWORD kSpinTime = 3500;
    Wheel g_bet, g_fortune;
    bool g_fortuneServer = false;      // the server sent the wheel of fortune fields
    long long g_fortuneNext = -1;      // seconds to the next spin (from the server)
    DWORD g_fortuneNextAt = 0;

    void DefaultWheels()
    {
        if (!g_bet.fromServer) g_bet.items = { T("+1 level"), T("No change"), T("-1 level"), T("+2 levels"), T("Destroyed"), T("No change") };
        if (!g_fortune.fromServer && g_fortune.items.empty())
        {
            // RGData\wheel.json: {"items": ["10,000 gold", ...]}
            HANDLE f = CreateFileA(".\\RGData\\wheel.json", GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
            if (f != INVALID_HANDLE_VALUE)
            {
                std::string raw(GetFileSize(f, nullptr), '\0');
                DWORD got = 0;
                ReadFile(f, raw.data(), static_cast<DWORD>(raw.size()), &got, nullptr);
                CloseHandle(f);
                if (raw.size() >= 3 && static_cast<unsigned char>(raw[0]) == 0xEF) raw.erase(0, 3);
                // simple string-list reading without a full parser: "items": [ "a", "b" ]
                const size_t at = raw.find("\"items\"");
                if (at != std::string::npos)
                    for (size_t q = raw.find('"', raw.find('[', at)); q != std::string::npos && q < raw.find(']', at); q = raw.find('"', q + 1))
                    {
                        const size_t e = raw.find('"', q + 1);
                        if (e == std::string::npos) break;
                        const std::string utf8 = raw.substr(q + 1, e - q - 1);
                        const int n = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
                        std::wstring w(n, L'\0');
                        MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), w.data(), n);
                        if (g_fortune.items.size() < 8) g_fortune.items.push_back(Lang::Tr(w));
                        q = e;
                    }
            }
            if (g_fortune.items.empty()) g_fortune.items = { L"10 000", L"50 000", L"100 000", L"Angel's Feather", L"5 x Seed of Power", L"Raid Box" };
        }
    }

    void StartSpin(Wheel& w, int index1, const std::wstring& text)
    {
        DefaultWheels();
        w.final = std::clamp(index1, 1, std::max(1, static_cast<int>(w.items.size()))) - 1;
        w.text = text;
        w.spinning = true;
        w.start = GetTickCount();
        w.state = T("Drawing…");
        w.doneEvent = &w == &g_bet ? "bet_done" : "wheel_done";
    }

    void TickWheel(Wheel& w)
    {
        if (!w.spinning || w.items.empty()) return;
        const DWORD el = GetTickCount() - w.start;
        const int n = static_cast<int>(w.items.size());
        if (el >= kSpinTime)
        {
            w.spinning = false;
            w.highlight = w.final;
            w.state = w.text.empty() ? w.items[w.final] : w.text;
            Extras::Toast(w.state);
            MessageBeep(MB_ICONASTERISK);
            Tracker::RaiseEvent(w.doneEvent);
            return;
        }
        // the wheel slows down and stops on the drawn field
        const double p = static_cast<double>(el) / kSpinTime;
        const double eased = 1.0 - (1.0 - p) * (1.0 - p) * (1.0 - p);
        w.highlight = static_cast<int>(eased * (n * 4 + w.final)) % n;
    }

    std::wstring WheelField(Wheel& w, int n)
    {
        DefaultWheels();
        if (n < 1 || n > static_cast<int>(w.items.size())) return L"";
        const bool lit = (w.spinning || !w.state.empty()) && w.highlight == n - 1;
        return (lit ? L">>  " : L"     ") + w.items[n - 1] + (lit ? L"  <<" : L"");
    }

    int Today()
    {
        SYSTEMTIME st; GetLocalTime(&st);
        return st.wYear * 10000 + st.wMonth * 100 + st.wDay;
    }
}

namespace Workshop
{
    void OnPacket(const std::string& text, bool isSend)
    {
        if (isSend) return;
        const auto t = Split(text, ' ');
        if (t.empty()) return;
        const std::string& h = t[0];

        // rg_upm_result <slot> <vnum> <new_level> <ok|fail|destroy|fixed>
        if (h == "rg_upm_result" && t.size() > 4)
        {
            const std::string& r = t[4];
            const std::wstring what = r == "ok" ? T("success") : r == "fail" ? T("failed") : r == "destroy" ? T("destroyed!") : T("repaired");
            g_upmLog.push_front(ItemName(I(t, 2)) + L" +" + std::to_wstring(I(t, 3)) + L"  –  " + what);
            while (g_upmLog.size() > 8) g_upmLog.pop_back();
        }
        // rg_upm_done <succeeded> <failed> <destroyed> <gold>
        else if (h == "rg_upm_done" && t.size() > 4)
        {
            g_upmSummary = T("Success: ") + std::to_wstring(I(t, 1)) + T(", failed: ") + std::to_wstring(I(t, 2)) +
                T(", destroyed: ") + std::to_wstring(I(t, 3)) + T(", cost: ") + Fmt(Ll(t, 4)) + L" " + T("gold");
            Extras::Toast(T("Upgrading finished"));
            Tracker::RaiseEvent("upgrade_done");
        }
        else if (h == "rg_upm_clear") { g_upmLog.clear(); g_upmSummary.clear(); }
        // rg_spp <slot> <level> <max> <chance> <stones> <attack> <defence> <element> <hp>
        else if (h == "rg_spp" && t.size() > 9)
        {
            g_spp.has = true;
            g_spp.slot = I(t, 1); g_spp.level = I(t, 2); g_spp.max = std::max(1, I(t, 3)); g_spp.chance = I(t, 4); g_spp.stones = I(t, 5);
            g_spp.atk = I(t, 6); g_spp.def = I(t, 7); g_spp.elem = I(t, 8); g_spp.hp = I(t, 9);
        }
        // rg_spp_result <ok|fail> <text>
        else if (h == "rg_spp_result" && t.size() > 1)
        {
            g_spp.last = (t[1] == "ok" ? T("Success! ") : T("Failed. ")) + Wide(Rest(text, 2));
            Extras::Toast(g_spp.last);
            Tracker::RaiseEvent("spp_done");
        }
        // rg_bet_wheel <field1>|<field2>|...   /   rg_wheel_items <field1>|<field2>|...  (wheel of fortune)
        else if ((h == "rg_bet_wheel" || h == "rg_wheel_items") && t.size() > 1)
        {
            Wheel& w = h == "rg_bet_wheel" ? g_bet : g_fortune;
            w.items.clear();
            for (const std::string& o : Split(Rest(text, 1), '|')) if (!o.empty() && w.items.size() < 8) w.items.push_back(Wide(o));
            w.fromServer = true;
            if (&w == &g_fortune) g_fortuneServer = true;
        }
        // rg_bet_result / rg_wheel_result <field number from 1> <text>
        else if ((h == "rg_bet_result" || h == "rg_wheel_result") && t.size() > 1)
            StartSpin(h == "rg_bet_result" ? g_bet : g_fortune, I(t, 1), Wide(Rest(text, 2)));
        // rg_wheel_state <0 = can spin | 1 = already today> <seconds_to_next>
        else if (h == "rg_wheel_state" && t.size() > 2)
        {
            g_fortuneServer = true;
            g_fortuneNext = I(t, 1) ? Ll(t, 2) : 0;
            g_fortuneNextAt = GetTickCount();
        }
    }

    void Tick()
    {
        TickWheel(g_bet);
        TickWheel(g_fortune);
    }

    // Spin the wheel of fortune: with a server - a request to the server; without one - a showcase (once a day, random result)
    void SpinFortune()
    {
        if (g_fortune.spinning) return;
        SendToServer("rg_wheel_spin");
        if (g_fortuneServer) return;
        const int today = Today();
        if (GetPrivateProfileIntA("wheel", "last", 0, ".\\RGStats.ini") == today && GetPrivateProfileIntA("mod", "wheel_unlimited", 0, ".\\RGMod.ini") == 0)
        {
            Extras::Toast(T("Wheel of fortune: next spin tomorrow"));
            return;
        }
        WritePrivateProfileStringA("wheel", "last", std::to_string(today).c_str(), ".\\RGStats.ini");
        DefaultWheels();
        StartSpin(g_fortune, 1 + rand() % static_cast<int>(g_fortune.items.size()), L"");
    }

    bool Value(const std::wstring& key, std::wstring& out)
    {
        auto set = [&](const std::wstring& v) { out = v; return true; };

        if (key.rfind(L"upm_log", 0) == 0)
        {
            const int n = _wtoi(key.c_str() + 7);
            return set(n >= 1 && n <= static_cast<int>(g_upmLog.size()) ? g_upmLog[n - 1] : L"");
        }
        if (key == L"upm_summary") return set(g_upmSummary.empty() ? T("Place items and choose a level.") : g_upmSummary);

        if (key.rfind(L"spp_", 0) == 0)
        {
            const std::wstring f = key.substr(4);
            if (f == L"has") return set(g_spp.has ? L"1" : L"0");
            if (!g_spp.has) return set(f.find(L"bar") != std::wstring::npos ? L"0" : L"-");
            if (f == L"level") return set(std::to_wstring(g_spp.level) + L" / " + std::to_wstring(g_spp.max));
            if (f == L"bar") return set(std::to_wstring(100 * g_spp.level / g_spp.max));
            if (f == L"chance") return set(std::to_wstring(g_spp.chance) + L"%");
            if (f == L"stones") return set(std::to_wstring(g_spp.stones));
            if (f == L"atk") return set(L"+" + std::to_wstring(g_spp.atk));
            if (f == L"def") return set(L"+" + std::to_wstring(g_spp.def));
            if (f == L"elem") return set(L"+" + std::to_wstring(g_spp.elem));
            if (f == L"hp") return set(L"+" + std::to_wstring(g_spp.hp));
            if (f == L"atk_bar") return set(std::to_wstring(std::min(100, g_spp.atk)));
            if (f == L"def_bar") return set(std::to_wstring(std::min(100, g_spp.def)));
            if (f == L"elem_bar") return set(std::to_wstring(std::min(100, g_spp.elem)));
            if (f == L"hp_bar") return set(std::to_wstring(std::min(100, g_spp.hp)));
            if (f == L"last") return set(g_spp.last);
            return false;
        }

        if (key.rfind(L"bet_o", 0) == 0) return set(WheelField(g_bet, _wtoi(key.c_str() + 5)));
        if (key == L"bet_state") return set(g_bet.state.empty() ? T("Place an item and bet.") : g_bet.state);
        if (key == L"bet_spin") return set(g_bet.spinning ? std::to_wstring(static_cast<int>(100 * (GetTickCount() - g_bet.start) / kSpinTime)) : L"0");
        if (key.rfind(L"wheel_o", 0) == 0) return set(WheelField(g_fortune, _wtoi(key.c_str() + 7)));
        if (key == L"wheel_spin") return set(g_fortune.spinning ? std::to_wstring(static_cast<int>(100 * (GetTickCount() - g_fortune.start) / kSpinTime)) : L"0");
        if (key == L"wheel_state")
        {
            if (!g_fortune.state.empty()) return set(g_fortune.state);
            if (g_fortuneServer && g_fortuneNext > 0)
            {
                const long long left = std::max<long long>(0, g_fortuneNext - (GetTickCount() - g_fortuneNextAt) / 1000);
                wchar_t b[64]; swprintf(b, 64, L"%lld:%02lld:%02lld", left / 3600, (left / 60) % 60, left % 60);
                return set(T("Next spin in ") + b);
            }
            if (!g_fortuneServer && GetPrivateProfileIntA("wheel", "last", 0, ".\\RGStats.ini") == Today()) return set(T("You already spun today – come back tomorrow!"));
            return set(T("Spin once a day!"));
        }
        return false;
    }
}
