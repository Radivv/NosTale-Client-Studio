#include "WindowLoader.h"
#include "../demo/Shared.h"
#include "../core/Utils/Logger.h"
#include "TNTIconWidget.h"
#include "../features/Tracker.h"
#include "../game/GameApi.h"
#include "../features/Lang.h"
#include "../features/Extras.h"
#include "../features/Collection.h"
#include "../features/Looks.h"
#include "../features/Workshop.h"
#include "../features/Discord.h"

#include <Windows.h>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <deque>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cmath>

#pragma warning(push, 0)
#include "nlohmann/json.hpp"
#pragma warning(pop)

using json = nlohmann::json;
using namespace RGShared;

namespace
{
    constexpr int16_t ContentX = 12;   // start of the window's client area (below the title bar)
    constexpr int16_t ContentY = 40;

    // ---------- text ----------
    std::wstring Utf8ToWide(const std::string& s)
    {
        if (s.empty()) return {};
        const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
        std::wstring w(n > 0 ? n : 0, L'\0');
        if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
        return w;
    }

    std::string Str(const json& j, const char* key, const char* def = "")
    {
        if (j.is_object() && j.contains(key) && j[key].is_string()) return j[key].get<std::string>();
        if (j.is_object() && j.contains(key) && j[key].is_number()) return j[key].dump();
        return def;
    }

    int Int(const json& j, const char* key, int def)
    {
        if (!j.is_object() || !j.contains(key)) return def;
        const json& v = j[key];
        if (v.is_number()) return v.get<int>();
        if (v.is_boolean()) return v.get<bool>() ? 1 : 0;
        if (v.is_string()) return atoi(v.get<std::string>().c_str());
        return def;
    }

    bool Bool(const json& j, const char* key, bool def)
    {
        if (!j.is_object() || !j.contains(key)) return def;
        const json& v = j[key];
        if (v.is_boolean()) return v.get<bool>();
        if (v.is_number()) return v.get<int>() != 0;
        return def;
    }

    Color ParseColor(const std::string& text, int alpha = 255)
    {
        // "#RRGGBB" or "#AARRGGBB"; a theme (e.g. Christmas) may swap the colour
        std::string h = Looks::ThemeColor(text);
        if (!h.empty() && h[0] == '#') h = h.substr(1);
        unsigned v = static_cast<unsigned>(strtoul(h.c_str(), nullptr, 16));
        int a = alpha;
        if (h.size() == 8) a = (v >> 24) & 0xFF;
        return Color(static_cast<uint8_t>(a), static_cast<uint8_t>((v >> 16) & 0xFF), static_cast<uint8_t>((v >> 8) & 0xFF), static_cast<uint8_t>(v & 0xFF));
    }

    struct Key { int vk = 0; bool alt = false, ctrl = false, shift = false; };

    int ParseHotkey(const std::string& name);

    // "F5", "NUM1", "ALT+1", "CTRL+SHIFT+Q", "Q", "5"
    Key ParseKey(std::string name)
    {
        Key k;
        for (char& c : name) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
        for (;;)
        {
            const size_t plus = name.find('+');
            if (plus == std::string::npos || plus + 1 >= name.size()) break;
            const std::string mod = name.substr(0, plus);
            if (mod == "ALT") k.alt = true; else if (mod == "CTRL") k.ctrl = true; else if (mod == "SHIFT") k.shift = true;
            name = name.substr(plus + 1);
        }
        k.vk = ParseHotkey(name);
        if (!k.vk && name.size() == 1 && ((name[0] >= 'A' && name[0] <= 'Z') || (name[0] >= '0' && name[0] <= '9'))) k.vk = name[0];
        if (!k.vk && name == "SPACE") k.vk = VK_SPACE;
        if (!k.vk && name == "TAB") k.vk = VK_TAB;
        return k;
    }

    bool KeyDown(const Key& k)
    {
        if (!k.vk) return false;
        auto down = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
        return down(k.vk) && down(VK_MENU) == k.alt && down(VK_CONTROL) == k.ctrl && down(VK_SHIFT) == k.shift;
    }

    bool GameFocused()
    {
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        return pid == GetCurrentProcessId();
    }

    int ParseHotkey(const std::string& name)
    {
        if (name.size() >= 2 && (name[0] == 'F' || name[0] == 'f'))
        {
            const int n = atoi(name.c_str() + 1);
            if (n >= 1 && n <= 12) return VK_F1 + n - 1;
        }
        if (name.rfind("NUM", 0) == 0 && name.size() == 4 && name[3] >= '0' && name[3] <= '9') return VK_NUMPAD0 + (name[3] - '0');
        return 0;
    }

    // ---------- window variables ----------
    struct Var
    {
        int number = 0;              // slider, counter, list (index)
        bool flag = false;           // checkbox
        WidgetKit::EditBox edit{};   // text field
        WidgetKit::Dropdown* dropdown = nullptr;
        std::vector<std::wstring> items;
        bool isText = false;
        bool isFlag = false;
    };

    int VarNumber(const Var& v)
    {
        if (v.isFlag) return v.flag ? 1 : 0;
        if (v.dropdown) return v.dropdown->Selected();
        return v.number;
    }

    struct Window;

    struct Action
    {
        Window* owner = nullptr;
        json spec;                   // one action or an array of actions
    };

    struct Progress
    {
        TEWControlWidget* fill = nullptr;
        int16_t left = 0, width = 0;
        std::string value;           // a number or a placeholder, e.g. "{var:power}"
        int max = 100;
    };

    struct LiveLabel
    {
        TEWLabel* label = nullptr;
        std::wstring templ;
    };

    struct Slot
    {
        TNTIconWidget* icon = nullptr;
        TEWLabel* info = nullptr;
        Rect rect{};                 // relative to the page
        TLBSWidget* page = nullptr;
        Action* onDrop = nullptr;
        std::string var;             // the dropped item's vnum goes here
    };

    struct Window
    {
        std::string id;
        std::wstring path;
        TEWCustomPanelWidget* frame = nullptr;
        std::vector<TLBSWidget*> pages;
        std::vector<WidgetKit::GameTab> tabs;
        int page = 0;
        Key hotkey;
        bool hotkeyWas = false;
        struct Bind { Key key; bool was = false; Action* act = nullptr; };
        std::vector<Bind> binds;                                 // keys -> actions (also work while the window is closed)
        std::string anchor;                                      // "top", "center", "bottom": centred horizontally
        int16_t anchorY = 0, anchorX = 0;
        bool adminOnly = false;                                  // "requires": "admin"
        std::wstring autoVisible;                                // placeholder: "0"/"" = hidden, otherwise visible
        std::string autoPacket;                                  // "autoSend": packet sent while the window is open
        DWORD autoEvery = 0, autoLast = 0;
        bool wasVisible = false;
        bool rememberVisible = true;                             // save visibility per character
        std::vector<std::string> saveVars;                       // variables saved per character
        struct LiveButton { TEWButtonWidget* button = nullptr; std::wstring templ, last; };
        std::vector<LiveButton> liveButtons;                     // buttons with a {placeholder} in their caption
        struct DynList { std::string var, source; size_t count = 0; };
        std::vector<DynList> dynLists;                           // dropdowns whose list changes
        WidgetKit::WindowRaiser raiser;
        std::map<std::string, std::unique_ptr<Var>> vars;
        std::vector<WidgetKit::Slider*> sliders;
        std::vector<std::unique_ptr<Action>> actions;
        std::vector<std::unique_ptr<std::pair<Window*, int>>> tabArgs;
        std::vector<Progress> bars;
        std::vector<LiveLabel> live;
        std::vector<Slot> slots;
        std::wstring lastDrop;       // description of the last dropped item
        std::vector<std::pair<std::string, Action*>> onPacket;   // packet header -> action
        std::vector<std::pair<std::string, Action*>> onEvent;    // event name -> action
        std::vector<std::string> showOn;                         // events that show the window
        DWORD hideAfter = 0, shownAt = 0;                        // hides itself hideAfter ms after showOn
    };

    std::map<std::wstring, std::unique_ptr<Window>> g_windows;   // key: file path
    std::vector<std::unique_ptr<Window>> g_retired;               // old window versions: their widgets may still call our actions
    std::map<std::wstring, FILETIME> g_stamps;
    TLBSWidget* g_root = nullptr;
    std::string g_char;                       // character name (section in RGCharacters.ini)

    // ---------- showcase mode: sample data for screenshots (RGData\\demo.json, RGData\\scenes.json) ----------
    bool g_demo = false;
    std::map<std::wstring, std::wstring> g_demoValues, g_sceneValues;
    std::string g_themeBeforeScene = "-";
    std::string g_pendingScene;

    // ---------- tutorial (RGData\\tutorial.json) ----------
    struct TutStep { std::wstring text; std::string find, window; double area[4] = { 0, 0, 0, 0 }; };
    std::vector<TutStep> g_tut;
    bool g_tutActive = false;
    int g_tutStep = 0;
    std::vector<TEWControlWidget*> g_tutFrame;    // 4 bars of the gold frame
    TLBSWidget* g_tutRoot = nullptr;

    bool TutValue(const std::wstring& key, std::wstring& out)
    {
        if (key == L"tut_active") { out = g_tutActive ? L"1" : L"0"; return true; }
        if (key == L"tut_step") { out = std::to_wstring(g_tutStep + 1) + L" / " + std::to_wstring(g_tut.size()); return true; }
        if (key == L"tut_text") { out = g_tutStep < static_cast<int>(g_tut.size()) ? Lang::Tr(g_tut[g_tutStep].text) : L""; return true; }
        return false;
    }

    bool DemoValue(const std::wstring& real, const std::wstring& key, std::wstring& out)
    {
        if (!g_demo) return false;
        for (const auto* m : { &g_sceneValues, &g_demoValues })
        {
            auto it = m->find(real);
            if (it == m->end()) it = m->find(key.substr(0, key.find(L'@')));
            if (it == m->end()) it = m->find(real.substr(0, real.find(L':')));
            if (it != m->end()) { out = it->second; return true; }
        }
        return false;
    }
    const char* kChars = ".\\RGCharacters.ini";
    Window* g_current = nullptr;   // the window whose action is running
    std::vector<std::string> g_packetTokens;   // {p0}..{p9} in onPacket actions

    Var& GetVar(Window* w, const std::string& name)
    {
        auto& slot = w->vars[name];
        if (!slot) slot = std::make_unique<Var>();
        return *slot;
    }

    // ---------- placeholders {gold}, {var:x} ----------
    std::wstring VarText(Window* w, const std::string& name)
    {
        auto it = w->vars.find(name);
        if (it == w->vars.end() || !it->second) return L"0";   // a counter not touched yet
        Var& v = *it->second;
        if (v.edit.Edit) return v.edit.Edit->GetText();
        if (v.dropdown)
        {
            const int i = v.dropdown->Selected();
            return (i >= 0 && i < (int)v.items.size()) ? v.items[i] : L"";
        }
        if (v.isText) return L"";
        return std::to_wstring(VarNumber(v));
    }

    std::wstring Expand(Window* w, const std::wstring& t)
    {
        if (t.find(L'{') == std::wstring::npos) return t;
        const GameState st = State();
        auto num = [](long long v) { return v < 0 ? std::wstring(L"?") : std::to_wstring(v); };
        std::wstring out;
        for (size_t i = 0; i < t.size(); i++)
        {
            if (t[i] != L'{') { out += t[i]; continue; }
            const size_t end = t.find(L'}', i);
            if (end == std::wstring::npos) { out += t.substr(i); break; }
            const std::wstring key = t.substr(i + 1, end - i - 1);
            i = end;
            if (key == L"gold") out += num(st.gold);
            else if (key == L"level") out += num(st.level);
            else if (key == L"joblevel") out += num(st.jobLevel);
            else if (key == L"exp") out += num(st.exp);
            else if (key == L"map") out += num(st.mapId);
            else if (key == L"x" || key == L"y")
            {
                int px = st.posX, py = st.posY;
                GameApi::PlayerPos(px, py);
                out += num(key == L"x" ? px : py);
            }
            else if (key == L"server") out += num(st.server);
            else if (key == L"channel") out += num(st.channel);
            else if (key == L"drop") out += st.lastDrop.empty() ? L"none" : Wide(st.lastDrop);
            else if (key == L"recv") out += std::to_wstring(st.recvCount);
            else if (key == L"send") out += std::to_wstring(st.sendCount);
            else if (key == L"time")
            {
                SYSTEMTIME tm; GetLocalTime(&tm);
                wchar_t buf[16]; swprintf(buf, 16, L"%02d:%02d:%02d", tm.wHour, tm.wMinute, tm.wSecond);
                out += buf;
            }
            else if (key == L"slot") out += w->lastDrop.empty() ? L"empty" : w->lastDrop;
            else if (key.rfind(L"var:", 0) == 0)
            {
                const std::wstring name = key.substr(4);
                out += VarText(w, Narrow(name));
            }
            else if (key.size() == 2 && key[0] == L'p' && iswdigit(key[1]))
            {
                const size_t i = key[1] - L'0';
                out += i < g_packetTokens.size() ? Wide(g_packetTokens[i]) : L"";
            }
            else
            {
                std::wstring v;
                // {item_name@q1} -> "item_name:<value of q1>";  {upm_cost@u1@goal} -> "upm_cost:<u1>:<goal>"
                std::wstring real;
                {
                    size_t at = key.find(L'@');
                    real = key.substr(0, at);
                    while (at != std::wstring::npos)
                    {
                        const size_t next = key.find(L'@', at + 1);
                        real += L":" + VarText(w, Narrow(key.substr(at + 1, next == std::wstring::npos ? std::wstring::npos : next - at - 1)));
                        at = next;
                    }
                }
                if (TutValue(real, v) || DemoValue(real, key, v) || Tracker::Value(real, v)) out += v;
                else out += L"{" + key + L"}";
            }
        }
        return out;
    }

    // ---------- actions ----------
    void ShowPage(Window* w, int index)
    {
        if (index < 0 || index >= (int)w->pages.size()) return;
        w->page = index;
        for (size_t i = 0; i < w->pages.size(); i++)
        {
            if (w->pages[i]) w->pages[i]->isVisible = ((int)i == index);
            if (i < w->tabs.size()) WidgetKit::SetGameTabOpen(w->tabs[i], (int)i == index);
        }
    }

    Window* FindWindowById(const std::string& id);

    int TemplInt(Window* w, const json& a, const char* key, int def)
    {
        if (!a.is_object() || !a.contains(key)) return def;
        const json& v = a[key];
        if (v.is_number()) return v.get<int>();
        if (v.is_string()) return _wtoi(Expand(w, Utf8ToWide(v.get<std::string>())).c_str());
        return def;
    }

    void RunOne(Window* w, const json& a)
    {
        const std::string type = Str(a, "type");
        if (type == "info")
            Inject("info " + Narrow(Expand(w, Lang::Tr(Utf8ToWide(Str(a, "text"))))).substr(0, 200));
        else if (type == "toast") Extras::Toast(Expand(w, Lang::Tr(Utf8ToWide(Str(a, "text")))));
        else if (type == "lang")
        {
            const std::string code = Str(a, "lang", "en");
            if (Lang::Set(code))
            {
                Collection::LoadNames();
                Extras::ReloadNames();
                RGWindows::ReloadAll();
                if (!g_char.empty()) WritePrivateProfileStringA(g_char.c_str(), "lang", code.c_str(), ".\\RGCharacters.ini");
            }
            else Extras::Toast(L"Missing file RGLang\\" + Utf8ToWide(code) + L".json");
        }
        else if (type == "useitem") Extras::UseItem(TemplInt(w, a, "vnum", 0));
        else if (type == "skill") Extras::UseSkill(TemplInt(w, a, "vnum", 0), Bool(a, "self", false));
        else if (type == "sound") MessageBeep(Str(a, "kind") == "warn" ? MB_ICONEXCLAMATION : MB_ICONASTERISK);
        else if (type == "login_claim") Extras::ClaimLogin();
        else if (type == "tryon") Looks::TryOn(Str(a, "slot", "auto"), TemplInt(w, a, "vnum", 0));
        else if (type == "tryon_reset") Looks::TryOnReset();
        else if (type == "wear") Looks::Wear(TemplInt(w, a, "vnum", 0));
        else if (type == "cinema")
        {
            const float speed = a.contains("speed") && a["speed"].is_number() ? a["speed"].get<float>() : 0.15f;
            Looks::ToggleCinema(speed, Bool(a, "hideUi", false));
        }
        else if (type == "daynight") Looks::SetDayNight(Str(a, "on", "toggle") == "toggle" ? !Looks::DayNight() : Bool(a, "on", true));
        else if (type == "theme") { Looks::SetTheme(Str(a, "name")); RGWindows::ReloadAll(); }
        else if (type == "screenshot") Looks::Screenshot();
        else if (type == "poll_vote") Looks::PollVote(TemplInt(w, a, "option", 0));
        else if (type == "demo")
        {
            const std::string on = Str(a, "on", "toggle");
            RGWindows::SetDemo(on == "toggle" ? !g_demo : Bool(a, "on", true));
        }
        else if (type == "scene") RGWindows::Scene(Str(a, "name"));
        else if (type == "hide_all") RGWindows::HideAll();
        else if (type == "tutorial") RGWindows::Tutorial(Str(a, "do", "start"));
        else if (type == "wheel_spin") Workshop::SpinFortune();
        else if (type == "recv")
            Inject(Narrow(Expand(w, Utf8ToWide(Str(a, "packet")))));
        else if (type == "send")
            SendToServer(Narrow(Expand(w, Utf8ToWide(Str(a, "packet")))));
        else if (type == "fog")
        {
            const std::string c = Str(a, "color", "default");
            if (c == "default") SetFog(-1, -1, -1);
            else { const Color col = ParseColor(c); SetFog(col.red, col.green, col.blue); }
        }
        else if (type == "page") ShowPage(w, Int(a, "index", 0));
        else if (type == "close") { if (w->frame) w->frame->isVisible = false; }
        else if (type == "set") GetVar(w, Str(a, "var")).number = TemplInt(w, a, "value", 0);
        else if (type == "add") GetVar(w, Str(a, "var")).number += TemplInt(w, a, "value", 1);
        else if (type == "show" || type == "hide" || type == "toggle")
        {
            Window* target = FindWindowById(Str(a, "window", w->id.c_str()));
            if (target && target->frame)
                target->frame->isVisible = type == "show" ? true : type == "hide" ? false : !target->frame->isVisible;
        }
        else if (type == "reset") Tracker::Reset(Str(a, "what", "stats"));
        else if (type == "filter") Tracker::SetFilter(Narrow(Expand(w, Utf8ToWide(Str(a, "text")))));
        else if (type == "pause") Tracker::TogglePause();
        else if (type == "camera")
        {
            if (a.contains("rotate")) GameApi::CameraRotate(a["rotate"].get<float>());
            if (a.contains("tilt")) GameApi::CameraTilt(a["tilt"].get<float>());
            if (a.contains("zoom")) GameApi::CameraZoom(a["zoom"].get<float>());
            if (a.contains("zoomMax")) GameApi::CameraSetZoomLimit(a["zoomMax"].get<float>());
            if (a.contains("zoomMaxScale"))
            {
                float now = 0.0f;
                if (GameApi::CameraValue("cam_zoom_max", now)) GameApi::CameraSetZoomLimit(now * a["zoomMaxScale"].get<float>());
            }
        }
        else if (type == "target")
        {
            if (!GameApi::TargetNearestMonster(Int(a, "range", 30))) Inject("info No monster nearby");
        }
        else if (type == "talk")
        {
            if (!GameApi::TalkNearestNpc(Int(a, "range", 30))) Inject("info No NPC nearby");
        }
        else if (type == "walk") GameApi::WalkTo(TemplInt(w, a, "x", 0), TemplInt(w, a, "y", 0));
        else if (type == "stop") GameApi::Stop();
        else if (type == "random")
        {
            const int lo = Int(a, "min", 0), hi = Int(a, "max", 99);
            GetVar(w, Str(a, "var")).number = lo + (hi > lo ? rand() % (hi - lo + 1) : 0);
        }
        else if (type == "if")
        {
            // {"type":"if","var":"roll","below":40,"then":[...],"else":[...]}
            const int v = VarNumber(GetVar(w, Str(a, "var")));
            const bool ok = a.contains("below") ? v < Int(a, "below", 0) : (a.contains("equals") ? v == Int(a, "equals", 0) : v != 0);
            const char* branch = ok ? "then" : "else";
            if (a.contains(branch))
            {
                const json& b = a[branch];
                if (b.is_array()) for (const json& x : b) RunOne(w, x); else RunOne(w, b);
            }
        }
        else if (!type.empty()) Logger::Log("[windows] unknown action: %s", type.c_str());
    }

    void Run(Action* act)
    {
        if (!act || !act->owner) return;
        try
        {
            if (act->spec.is_array()) { for (const json& a : act->spec) RunOne(act->owner, a); }
            else if (act->spec.is_object()) RunOne(act->owner, act->spec);
        }
        catch (const std::exception& e) { Logger::Log("[windows] action error: %s", e.what()); }
    }

    void __cdecl OnClickAction(void* arg) { Run(static_cast<Action*>(arg)); }
    void __cdecl OnSliderAction(void* arg, int) { Run(static_cast<Action*>(arg)); }
    void __cdecl OnPickAction(void* arg, int) { Run(static_cast<Action*>(arg)); }
    void __cdecl OnTabClick(void* arg)
    {
        auto* p = static_cast<std::pair<Window*, int>*>(arg);
        ShowPage(p->first, p->second);
    }

    Action* MakeAction(Window* w, const json& item, const char* key = "action")
    {
        if (!item.is_object() || !item.contains(key)) return nullptr;
        auto act = std::make_unique<Action>();
        act->owner = w;
        act->spec = item[key];
        Action* raw = act.get();
        w->actions.push_back(std::move(act));
        return raw;
    }

    // ---------- building elements ----------
    void BuildWidget(Window* w, TLBSWidget* page, const json& it)
    {
        const std::string type = Str(it, "type");
        const auto x = static_cast<int16_t>(Int(it, "x", 0));
        const auto y = static_cast<int16_t>(Int(it, "y", 0));
        const auto width = static_cast<int16_t>(Int(it, "w", 120));
        const auto height = static_cast<int16_t>(Int(it, "h", 16));
        const std::string var = Str(it, "var");
        const std::wstring raw = Utf8ToWide(Str(it, "text"));
        const std::wstring text = type == "edit" ? raw : Lang::Tr(raw);

        if (type == "label")
        {
            TEWLabel* l = Label(page, x, y, width, text.c_str(), static_cast<uint8_t>(Int(it, "align", 1)));
            if (l && text.find(L'{') != std::wstring::npos) w->live.push_back({ l, text });
        }
        else if (type == "button")
        {
            TEWButtonWidget* b = Button(page, x, y, width, text.c_str(), &OnClickAction, MakeAction(w, it));
            if (b && text.find(L'{') != std::wstring::npos) w->liveButtons.push_back({ b, text, L"" });
        }
        else if (type == "rect")
        {
            Fill(page, x, y, width, height, ParseColor(Str(it, "color", "#202020"), Int(it, "alpha", 255)));
        }
        else if (type == "progress")
        {
            Fill(page, x, y, width, height, ParseColor(Str(it, "back", "#141414")));
            Progress bar;
            bar.left = static_cast<int16_t>(x + 2);
            bar.width = static_cast<int16_t>(width - 4);
            bar.fill = Fill(page, bar.left, static_cast<int16_t>(y + 2), bar.width, static_cast<int16_t>(height - 4), ParseColor(Str(it, "color", "#3cc83c")));
            bar.value = Str(it, "value", "0");
            bar.max = Int(it, "max", 100);
            if (bar.fill) w->bars.push_back(bar);
        }
        else if (type == "checkbox")
        {
            Var& v = GetVar(w, var.empty() ? "_cb" + std::to_string(w->vars.size()) : var);
            v.isFlag = true;
            v.flag = Bool(it, "checked", false);
            if (TLBSWidget* box = WidgetKit::CreateLabeledCheckbox(Host(), x, y, text.c_str(), width, &v.flag, &OnClickAction, MakeAction(w, it)))
                AddChild(page, box);
        }
        else if (type == "slider")
        {
            Var& v = GetVar(w, var.empty() ? "_sl" + std::to_string(w->vars.size()) : var);
            v.number = Int(it, "value", Int(it, "min", 0));
            WidgetKit::Slider::Desc d;
            d.X = x; d.Y = y; d.Width = width;
            d.Min = Int(it, "min", 0); d.Max = Int(it, "max", 100); d.Step = Int(it, "step", 1);
            d.Value = &v.number;
            d.ValueWidth = static_cast<int16_t>(Int(it, "valueWidth", 50));
            static std::deque<std::wstring> suffixes;   // the string must live as long as the slider
            suffixes.push_back(Utf8ToWide(Str(it, "suffix")));
            d.Suffix = suffixes.back().empty() ? nullptr : suffixes.back().c_str();
            if (Action* a = MakeAction(w, it)) { d.OnChange = &OnSliderAction; d.Argument = a; }
            if (WidgetKit::Slider* s = WidgetKit::Slider::Create(Host(), d)) { AddChild(page, s->Widget()); w->sliders.push_back(s); }
        }
        else if (type == "dropdown")
        {
            Var& v = GetVar(w, var.empty() ? "_dd" + std::to_string(w->vars.size()) : var);
            if (it.contains("items") && it["items"].is_array())
                for (const json& s : it["items"]) if (s.is_string()) v.items.push_back(Lang::Tr(Utf8ToWide(s.get<std::string>())));
            const std::string source = Str(it, "source");
            if (!source.empty())
            {
                v.items = Looks::ListNames(source);
                if (Looks::ListIsDynamic(source)) w->dynLists.push_back({ var, source, v.items.size() });
            }
            WidgetKit::Dropdown::Desc d;
            d.X = x; d.Y = y; d.Width = width;
            d.VisibleRows = Int(it, "rows", 6);
            static std::deque<std::wstring> placeholders;
            placeholders.push_back(text);
            d.Placeholder = placeholders.back().c_str();
            d.Filterable = Bool(it, "filter", false);
            if (Action* a = MakeAction(w, it)) { d.OnPick = &OnPickAction; d.Argument = a; }
            v.dropdown = WidgetKit::Dropdown::Create(Host(), d);
            if (v.dropdown) { v.dropdown->SetItems(v.items); AddChild(page, v.dropdown->Widget()); }
        }
        else if (type == "edit")
        {
            Var& v = GetVar(w, var.empty() ? "_ed" + std::to_string(w->vars.size()) : var);
            v.isText = true;
            v.edit = WidgetKit::CreateEditBox(Host(), x, y, static_cast<uint16_t>(width), static_cast<uint16_t>(Int(it, "h", 22)));
            if (v.edit.Frame) AddChild(page, v.edit.Frame);
            if (v.edit.Edit && !text.empty()) v.edit.Edit->SetText(text.c_str());
        }
        else if (type == "slot")
        {
            Fill(page, x, y, 44, 44, ParseColor(Str(it, "color", "#c8aa3c")));
            Fill(page, static_cast<int16_t>(x + 2), static_cast<int16_t>(y + 2), 40, 40, ParseColor("#19191e"));
            Slot s;
            s.page = page;
            s.rect = { x, y, static_cast<int16_t>(x + 44), static_cast<int16_t>(y + 44) };
            s.onDrop = MakeAction(w, it, "onDrop");
            s.var = var;
            s.icon = Widget::Create<TNTIconWidget>(Host());
            if (s.icon)
            {
                s.icon->rect = { static_cast<int16_t>(x + 4), static_cast<int16_t>(y + 4), static_cast<int16_t>(x + 40), static_cast<int16_t>(y + 40) };
                static_cast<TLBSWidget*>(s.icon)->isVisible = false;
                static_cast<TLBSWidget*>(s.icon)->isInteractable = false;
                AddChild(page, s.icon);
                w->slots.push_back(s);
            }
        }
        else Logger::Log("[windows] unknown element: %s", type.c_str());
    }

    std::unique_ptr<Window> BuildWindow(const std::wstring& path, const json& doc)
    {
        auto w = std::make_unique<Window>();
        w->path = path;
        w->id = Str(doc, "id", "window");
        const std::wstring title = Looks::ThemeTitle(Lang::Tr(Utf8ToWide(Str(doc, "title", "Window"))));
        const auto width = static_cast<uint16_t>(Int(doc, "w", 300));
        const auto height = static_cast<uint16_t>(Int(doc, "h", 200));
        const bool tabbed = doc.contains("pages") && doc["pages"].is_array() && !doc["pages"].empty();

        static std::deque<std::wstring> titles;   // WidgetKit keeps a pointer to the title
        titles.push_back(title);
        const WidgetKit::WindowDesc desc{ tabbed ? WidgetKit::WindowStyle::Tabbed : WidgetKit::WindowStyle::Plain,
            static_cast<int16_t>(Int(doc, "x", 100)), static_cast<int16_t>(Int(doc, "y", 100)), width, height,
            titles.back().c_str(), Bool(doc, "close", true) };
        w->frame = WidgetKit::CreateGameWindow(Host(), desc);
        if (!w->frame) return nullptr;
        w->hotkey = ParseKey(Str(doc, "hotkey"));
        w->anchor = Str(doc, "anchor");
        w->anchorY = static_cast<int16_t>(Int(doc, "y", 0));
        w->anchorX = static_cast<int16_t>(Int(doc, "x", 0));
        w->adminOnly = Str(doc, "requires") == "admin";
        w->autoVisible = Utf8ToWide(Str(doc, "autoVisible"));
        if (doc.contains("autoSend") && doc["autoSend"].is_object())
        {
            w->autoPacket = Str(doc["autoSend"], "packet");
            w->autoEvery = static_cast<DWORD>(Int(doc["autoSend"], "every", 0));
        }
        w->rememberVisible = !doc.contains("showOn") && w->autoVisible.empty() && !w->adminOnly && Bool(doc, "remember", true);
        if (doc.contains("saveVars") && doc["saveVars"].is_array())
            for (const json& v : doc["saveVars"]) if (v.is_string()) w->saveVars.push_back(v.get<std::string>());

        if (tabbed)
        {
            const json& pages = doc["pages"];
            const int count = static_cast<int>(pages.size());
            for (int i = 0; i < count; i++)
            {
                TLBSWidget* page = Page(w->frame, static_cast<int16_t>(width), static_cast<int16_t>(height));
                w->pages.push_back(page);
                if (page && pages[i].contains("widgets") && pages[i]["widgets"].is_array())
                    for (const json& it : pages[i]["widgets"]) BuildWidget(w.get(), page, it);
            }
            for (int i = 0; i < count; i++)
            {
                auto arg = std::make_unique<std::pair<Window*, int>>(w.get(), i);
                static std::deque<std::wstring> captions;
                captions.push_back(Lang::Tr(Utf8ToWide(Str(pages[i], "title", "Page"))));
                w->tabs.push_back(WidgetKit::CreateGameTab(Host(), w->frame, i, count, captions.back().c_str(), &OnTabClick, arg.get()));
                w->tabArgs.push_back(std::move(arg));
            }
            ShowPage(w.get(), 0);
        }
        else
        {
            TLBSWidget* page = Widget::Create<TLBSWidget>(Host());
            if (page)
            {
                page->rect = { ContentX, ContentY, static_cast<int16_t>(width - ContentX), static_cast<int16_t>(height - 12) };
                AddChild(w->frame, page);
                w->pages.push_back(page);
                if (doc.contains("widgets") && doc["widgets"].is_array())
                    for (const json& it : doc["widgets"]) BuildWidget(w.get(), page, it);
            }
        }
        w->frame->isVisible = Bool(doc, "visible", true);

        auto bind = [&](const char* listKey, const char* nameKey, std::vector<std::pair<std::string, Action*>>& out)
        {
            if (!doc.contains(listKey) || !doc[listKey].is_array()) return;
            for (const json& e : doc[listKey])
            {
                const std::string name = Str(e, nameKey);
                if (name.empty()) continue;
                if (Action* act = MakeAction(w.get(), e)) out.push_back({ name, act });
            }
        };
        bind("onPacket", "header", w->onPacket);
        bind("onEvent", "event", w->onEvent);
        if (doc.contains("binds") && doc["binds"].is_array())
            for (const json& e : doc["binds"])
            {
                Window::Bind b;
                b.key = ParseKey(Str(e, "key"));
                b.act = MakeAction(w.get(), e);
                if (b.key.vk && b.act) w->binds.push_back(b);
            }
        if (doc.contains("showOn"))
        {
            const json& so = doc["showOn"];
            if (so.is_string()) w->showOn.push_back(so.get<std::string>());
            else if (so.is_array()) for (const json& x : so) if (x.is_string()) w->showOn.push_back(x.get<std::string>());
        }
        if (doc.contains("hideAfter") && doc["hideAfter"].is_number()) w->hideAfter = doc["hideAfter"].get<DWORD>();
        return w;
    }

    // ---------- files ----------
    bool ReadWholeFile(const std::wstring& path, std::string& out)
    {
        HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) return false;
        const DWORD size = GetFileSize(h, nullptr);
        if (size == INVALID_FILE_SIZE || size > 1024 * 1024) { CloseHandle(h); return false; }
        out.resize(size);
        DWORD got = 0;
        const BOOL ok = size == 0 || ::ReadFile(h, out.data(), size, &got, nullptr);
        CloseHandle(h);
        if (!ok || got != size) return false;
        if (out.size() >= 3 && (uint8_t)out[0] == 0xEF && (uint8_t)out[1] == 0xBB && (uint8_t)out[2] == 0xBF) out.erase(0, 3);
        return true;
    }

    void HideWindow(Window* w)
    {
        // Widgets are not deleted (the game may still use them) - only hidden.
        if (w && w->frame) w->frame->isVisible = false;
    }

    void ApplyLayout(Window* w);
    void PlaceAnchored(Window* w);

    void LoadFile(const std::wstring& path)
    {
        std::string text;
        if (!ReadWholeFile(path, text)) return;
        json doc = json::parse(text, nullptr, false, true);
        if (doc.is_discarded() || !doc.is_object())
        {
            Logger::Log("[windows] bad JSON in %ls - skipping", path.c_str());
            return;
        }
        auto old = g_windows.find(path);
        int16_t keepX = -1, keepY = -1;
        bool keepVisible = true;
        if (old != g_windows.end() && old->second)
        {
            if (old->second->frame) { keepX = old->second->frame->rect.left; keepY = old->second->frame->rect.top; keepVisible = old->second->frame->isVisible; }
            HideWindow(old->second.get());
        }
        auto w = BuildWindow(path, doc);
        if (!w) { Logger::Log("[windows] could not build a window from %ls", path.c_str()); return; }
        ApplyLayout(w.get());
        // After a file change the window stays where the player moved it.
        if (keepX >= 0)
        {
            const int16_t dx = static_cast<int16_t>(keepX - w->frame->rect.left), dy = static_cast<int16_t>(keepY - w->frame->rect.top);
            w->frame->rect.left += dx; w->frame->rect.right += dx; w->frame->rect.top += dy; w->frame->rect.bottom += dy;
            w->frame->isVisible = keepVisible;
        }
        PlaceAnchored(w.get());
        AddChild(g_root, w->frame);
        Logger::Log("[windows] loaded %ls (id %s)", path.c_str(), w->id.c_str());
        if (old != g_windows.end() && old->second) g_retired.push_back(std::move(old->second));
        g_windows[path] = std::move(w);
    }

    void ScanFolder()
    {
        std::map<std::wstring, FILETIME> now;
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW(L"RGWindows\\*.json", &fd);
        if (h != INVALID_HANDLE_VALUE)
        {
            do
            {
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                now[std::wstring(L"RGWindows\\") + fd.cFileName] = fd.ftLastWriteTime;
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
        for (const auto& [path, stamp] : now)
        {
            auto it = g_stamps.find(path);
            if (it == g_stamps.end() || CompareFileTime(&it->second, &stamp) != 0)
            {
                g_stamps[path] = stamp;
                try { LoadFile(path); }
                catch (const std::exception& e) { Logger::Log("[windows] error in %ls: %s", path.c_str(), e.what()); }
            }
        }
        for (auto it = g_stamps.begin(); it != g_stamps.end();)
        {
            if (now.find(it->first) == now.end())
            {
                auto w = g_windows.find(it->first);
                if (w != g_windows.end()) { HideWindow(w->second.get()); g_retired.push_back(std::move(w->second)); g_windows.erase(w); }
                Logger::Log("[windows] file removed %ls", it->first.c_str());
                it = g_stamps.erase(it);
            }
            else ++it;
        }
    }

    Window* FindWindowById(const std::string& id)
    {
        for (auto& [path, w] : g_windows) if (w && w->id == id) return w.get();
        return nullptr;
    }

    // ---------- dragging into slots ----------
    TLBSWidget* g_drag = nullptr;
    bool g_wasDragging = false;
    uint8_t g_dragFields[0xBC - 0x70]{};

    void WatchDrag(int mouseX, int mouseY)
    {
        TLBSWidget* drag = nullptr;
        if (g_root && g_root->childrenList && g_root->childrenList->list)
            for (uint32_t i = 0; i < g_root->childrenList->count; i++)
                if (IsClass(g_root->childrenList->list[i], "TNTDragIconWidget")) { drag = g_root->childrenList->list[i]; break; }
        const bool dragging = drag && drag->isVisible;
        if (dragging)
        {
            if (!IsBadReadPtr(reinterpret_cast<uint8_t*>(drag) + 0x70, sizeof(g_dragFields)))
                memcpy(g_dragFields, reinterpret_cast<uint8_t*>(drag) + 0x70, sizeof(g_dragFields));
        }
        else if (g_wasDragging)
        {
            for (auto& [path, w] : g_windows)
            {
                if (!w || !w->frame || !w->frame->isVisible) continue;
                for (Slot& s : w->slots)
                {
                    if (!s.page || !s.page->isVisible) continue;
                    int left = 0, top = 0;
                    for (const TLBSWidget* at = s.page; at; at = at->parent) { left += at->rect.left; top += at->rect.top; }
                    if (mouseX < left + s.rect.left || mouseX >= left + s.rect.right || mouseY < top + s.rect.top || mouseY >= top + s.rect.bottom) continue;

                    const uint8_t kind = g_dragFields[0xB4 - 0x70];
                    const int16_t tab = *reinterpret_cast<const int16_t*>(g_dragFields + (0xB6 - 0x70));
                    const int16_t index = *reinterpret_cast<const int16_t*>(g_dragFields + (0xB8 - 0x70));
                    auto* bytes = reinterpret_cast<uint8_t*>(s.icon);
                    // plain values only; the image gets its own copy (see docs/FIXES.md, item 12)
                    memcpy(bytes + 0x70, g_dragFields, 0x78 - 0x70);
                    memcpy(bytes + 0x98, g_dragFields + (0x98 - 0x70), 0xB0 - 0x98);
                    memcpy(bytes + 0xB4, g_dragFields + (0xB4 - 0x70), 0xBC - 0xB4);
                    *reinterpret_cast<TNTIconWidget**>(bytes + 0x74) = s.icon;
                    const auto* img = *reinterpret_cast<uint8_t* const*>(g_dragFields + (0xB0 - 0x70));
                    if (img && !IsBadReadPtr(img, 0x24))
                    {
                        auto* own = static_cast<uint8_t*>(::operator new(0x40));
                        memcpy(own, img, 0x24);
                        *reinterpret_cast<uint8_t**>(bytes + 0xB0) = own;
                    }
                    s.icon->resized = true;
                    static_cast<TLBSWidget*>(s.icon)->isVisible = true;
                    wchar_t buf[96];
                    swprintf(buf, 96, L"%ls (tab %d, slot %d)", kind == 2 ? L"item" : (kind == 3 ? L"skill" : L"icon"), tab, index);
                    w->lastDrop = buf;
                    if (!s.var.empty() && kind == 2)
                    {
                        const int vnum = Extras::InventoryVnum(tab, index);
                        GetVar(w.get(), s.var).number = vnum;
                        GetVar(w.get(), s.var + "_slot").number = index;   // inventory slot (for packets)
                        Logger::Log("[windows] slot %s = item %d", s.var.c_str(), vnum);
                    }
                    Logger::Log("[windows] %s: icon dropped, kind %d, tab %d, slot %d", w->id.c_str(), kind, tab, index);
                    Run(s.onDrop);
                }
            }
        }
        g_wasDragging = dragging;
    }

    // ---------- per-character layout (RGCharacters.ini) ----------
    void MoveFrame(Window* w, int16_t x, int16_t y)
    {
        if (!w || !w->frame) return;
        const int16_t dx = static_cast<int16_t>(x - w->frame->rect.left), dy = static_cast<int16_t>(y - w->frame->rect.top);
        w->frame->rect.left += dx; w->frame->rect.right += dx; w->frame->rect.top += dy; w->frame->rect.bottom += dy;
    }

    int g_mouseX = 0, g_mouseY = 0;

    void PlaceAnchored(Window* w)
    {
        if (!w || !w->frame || w->anchor.empty() || !g_root) return;
        if (w->anchor == "mouse")
        {
            const int sw = g_root->rect.right - g_root->rect.left, sh = g_root->rect.bottom - g_root->rect.top;
            const int ww = w->frame->rect.right - w->frame->rect.left, wh = w->frame->rect.bottom - w->frame->rect.top;
            int x = g_mouseX + w->anchorX, y = g_mouseY + w->anchorY;
            if (x + ww > sw) x = g_mouseX - ww - 10;
            if (y + wh > sh) y = sh - wh;
            MoveFrame(w, static_cast<int16_t>(std::max(0, x)), static_cast<int16_t>(std::max(0, y)));
            return;
        }
        const int sw = g_root->rect.right - g_root->rect.left, sh = g_root->rect.bottom - g_root->rect.top;
        const int ww = w->frame->rect.right - w->frame->rect.left, wh = w->frame->rect.bottom - w->frame->rect.top;
        if (sw <= 0 || sh <= 0) return;
        int y = w->anchorY;
        if (w->anchor == "center") y = (sh - wh) / 2 + w->anchorY;
        else if (w->anchor == "bottom") y = sh - wh - w->anchorY;
        int x = (sw - ww) / 2;
        if (w->anchor.find("right") != std::string::npos) { x = sw - ww - w->anchorX; if (w->anchor == "bottomright") y = sh - wh - w->anchorY; else y = w->anchorY; }
        MoveFrame(w, static_cast<int16_t>(x), static_cast<int16_t>(y));
    }

    std::map<std::string, std::string> g_savedCache;

    void ApplyLayout(Window* w)
    {
        if (g_char.empty() || !w || !w->frame) return;
        char buf[64] = {};
        GetPrivateProfileStringA(g_char.c_str(), w->id.c_str(), "", buf, sizeof(buf), kChars);
        int x = 0, y = 0, v = 0;
        if (buf[0] && sscanf_s(buf, "%d,%d,%d", &x, &y, &v) == 3)
        {
            if (w->anchor.empty()) MoveFrame(w, static_cast<int16_t>(x), static_cast<int16_t>(y));
            if (w->rememberVisible) w->frame->isVisible = v != 0;
            g_savedCache[w->id] = buf;
        }
        for (const std::string& name : w->saveVars)
        {
            const std::string key = w->id + "." + name;
            char val[32] = {};
            GetPrivateProfileStringA(g_char.c_str(), key.c_str(), "", val, sizeof(val), kChars);
            if (!val[0]) continue;
            Var& v = GetVar(w, name);
            if (v.isText && v.edit.Edit) { const std::wstring t = Wide(val); v.edit.Edit->SetText(t.c_str()); }
            else v.number = atoi(val);
            g_savedCache[key] = val;
        }
    }

    void SaveLayout(Window* w)
    {
        if (g_char.empty() || !w || !w->frame) return;
        char buf[64];
        snprintf(buf, sizeof(buf), "%d,%d,%d", w->frame->rect.left, w->frame->rect.top, w->frame->isVisible ? 1 : 0);
        if (g_savedCache[w->id] != buf) { g_savedCache[w->id] = buf; WritePrivateProfileStringA(g_char.c_str(), w->id.c_str(), buf, kChars); }
        for (const std::string& name : w->saveVars)
        {
            const std::string key = w->id + "." + name;
            Var& v = GetVar(w, name);
            const std::string val = v.isText ? Narrow(VarText(w, name)).substr(0, 30) : std::to_string(VarNumber(v));
            if (g_savedCache[key] != val) { g_savedCache[key] = val; WritePrivateProfileStringA(g_char.c_str(), key.c_str(), val.c_str(), kChars); }
        }
    }

    // ---------- tutorial: frame around a game element ----------
    std::string ClassName(const TLBSWidget* w)
    {
        if (!w || IsBadReadPtr(w, 4)) return "";
        const uintptr_t vt = w->vTable;
        if (!vt || IsBadReadPtr(reinterpret_cast<const void*>(vt - 0x2C), 4)) return "";
        const auto* name = *reinterpret_cast<const uint8_t* const*>(vt - 0x2C);
        if (!name || IsBadReadPtr(name, 1) || IsBadReadPtr(name, name[0] + 1u)) return "";
        return std::string(reinterpret_cast<const char*>(name + 1), name[0]);
    }

    // first visible element whose class contains "part"; returns its screen position
    bool FindByClass(const TLBSWidget* w, const std::string& part, int ox, int oy, int depth, RECT& out)
    {
        if (!w || depth > 20 || IsBadReadPtr(w, sizeof(TLBSWidget)) || !w->isVisible) return false;
        const int left = ox + w->rect.left, top = oy + w->rect.top;
        if (depth > 0 && ClassName(w).find(part) != std::string::npos)
        {
            out = { left, top, ox + w->rect.right, oy + w->rect.bottom };
            return out.right > out.left && out.bottom > out.top;
        }
        const auto* list = w->childrenList;
        if (list && !IsBadReadPtr(list, 0x10) && list->list && list->count < 4096 && !IsBadReadPtr(list->list, list->count * 4))
            for (uint32_t i = 0; i < list->count; i++) if (FindByClass(list->list[i], part, left, top, depth + 1, out)) return true;
        return false;
    }

    void TutorialDraw(TLBSWidget* root)
    {
        if (root != g_tutRoot) { g_tutFrame.clear(); g_tutRoot = root; }
        auto hide = [] { for (TEWControlWidget* f : g_tutFrame) if (f) static_cast<TLBSWidget*>(f)->isVisible = false; };
        if (!g_tutActive || g_tutStep >= static_cast<int>(g_tut.size())) { hide(); return; }
        const TutStep& st = g_tut[g_tutStep];
        const int sw = root->rect.right - root->rect.left, sh = root->rect.bottom - root->rect.top;
        RECT r{ 0, 0, 0, 0 };
        bool ok = false;
        if (!st.window.empty())
            for (auto& [path, w] : g_windows)
                if (w && w->id == st.window && w->frame)
                {
                    w->frame->isVisible = true;
                    r = { w->frame->rect.left, w->frame->rect.top, w->frame->rect.right, w->frame->rect.bottom };
                    ok = true;
                }
        if (!ok && !st.find.empty()) ok = FindByClass(root, st.find, 0, 0, 0, r);
        if (!ok && st.area[2] > 0)
        {
            r = { static_cast<LONG>(st.area[0] * sw), static_cast<LONG>(st.area[1] * sh),
                  static_cast<LONG>((st.area[0] + st.area[2]) * sw), static_cast<LONG>((st.area[1] + st.area[3]) * sh) };
            ok = true;
        }
        if (!ok) { hide(); return; }
        if (g_tutFrame.empty())
            for (int i = 0; i < 4; i++)
            {
                TEWControlWidget* f = Fill(root, 0, 0, 1, 1, ParseColor("#e6c34a"));
                if (f) static_cast<TLBSWidget*>(f)->isInteractable = false;
                g_tutFrame.push_back(f);
            }
        const bool blink = (GetTickCount() / 450) % 3 != 0;
        const int16_t t = 3, l = static_cast<int16_t>(r.left - 4), tp = static_cast<int16_t>(r.top - 4),
                      rt = static_cast<int16_t>(r.right + 4), bt = static_cast<int16_t>(r.bottom + 4);
        const Rect rects[4] = { { l, tp, rt, static_cast<int16_t>(tp + t) }, { l, static_cast<int16_t>(bt - t), rt, bt },
                                    { l, tp, static_cast<int16_t>(l + t), bt }, { static_cast<int16_t>(rt - t), tp, rt, bt } };
        for (int i = 0; i < 4; i++)
        {
            if (!g_tutFrame[i]) continue;
            TLBSWidget* w = g_tutFrame[i];
            w->rect = rects[i];
            w->isVisible = blink;
        }
    }

    void TutorialLoad()
    {
        g_tut.clear();
        HANDLE f = CreateFileA(".\\RGData\\tutorial.json", GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (f == INVALID_HANDLE_VALUE) return;
        std::string raw(GetFileSize(f, nullptr), '\0');
        DWORD got = 0;
        ReadFile(f, raw.data(), static_cast<DWORD>(raw.size()), &got, nullptr);
        CloseHandle(f);
        json doc = json::parse(raw, nullptr, false, true);
        if (doc.is_discarded() || !doc.contains("steps") || !doc["steps"].is_array()) return;
        for (const json& s : doc["steps"])
        {
            TutStep st;
            st.text = Utf8ToWide(Str(s, "text"));
            st.find = Str(s, "find");
            st.window = Str(s, "window");
            if (s.contains("area") && s["area"].is_array() && s["area"].size() == 4)
                for (int i = 0; i < 4; i++) st.area[i] = s["area"][i].get<double>();
            g_tut.push_back(st);
        }
    }

    // ---------- snow (Christmas theme) ----------
    struct Flake { TEWControlWidget* w = nullptr; float x = 0, y = 0, vy = 0, phase = 0; int16_t size = 2; };
    std::vector<Flake> g_snow;
    TLBSWidget* g_snowRoot = nullptr;

    void Snow(TLBSWidget* root)
    {
        static DWORD last = GetTickCount();
        const DWORD now = GetTickCount();
        const float dt = std::min(0.1f, (now - last) / 1000.0f);
        last = now;
        const bool want = Looks::ThemeSnow() && GetPrivateProfileIntA("mod", "snow", 1, ".\\RGMod.ini") != 0;
        if (root != g_snowRoot) { g_snow.clear(); g_snowRoot = root; }
        if (!want) { for (Flake& f : g_snow) if (f.w) static_cast<TLBSWidget*>(f.w)->isVisible = false; return; }
        const int sw = root->rect.right - root->rect.left, sh = root->rect.bottom - root->rect.top;
        if (sw <= 0 || sh <= 0) return;
        if (g_snow.empty())
        {
            for (int i = 0; i < 70; i++)
            {
                Flake f;
                f.size = static_cast<int16_t>(2 + rand() % 3);
                f.x = static_cast<float>(rand() % sw); f.y = static_cast<float>(rand() % sh);
                f.vy = 25.0f + rand() % 40; f.phase = (rand() % 628) / 100.0f;
                f.w = Fill(root, static_cast<int16_t>(f.x), static_cast<int16_t>(f.y), f.size, f.size, Color(static_cast<uint8_t>(150 + rand() % 100), 255, 255, 255));
                if (f.w) static_cast<TLBSWidget*>(f.w)->isInteractable = false;
                g_snow.push_back(f);
            }
        }
        for (Flake& f : g_snow)
        {
            if (!f.w) continue;
            f.y += f.vy * dt;
            f.phase += dt;
            if (f.y > sh) { f.y = -5; f.x = static_cast<float>(rand() % sw); }
            const int16_t x = static_cast<int16_t>(f.x + std::sin(f.phase) * 12.0f), y = static_cast<int16_t>(f.y);
            TLBSWidget* w = f.w;
            w->isVisible = true;
            w->rect = { x, y, static_cast<int16_t>(x + f.size), static_cast<int16_t>(y + f.size) };
        }
    }

    // ---------- refresh ----------
    void Refresh(Window* w)
    {
        for (LiveLabel& l : w->live) SetLabel(l.label, Expand(w, l.templ));
        for (Window::LiveButton& b : w->liveButtons)
        {
            const std::wstring now = Expand(w, b.templ);
            if (now == b.last) continue;
            b.last = now;
            if (now.empty()) { b.button->isVisible = false; continue; }
            b.button->isVisible = true;
            b.button->SetCaption(now.c_str());
        }
        for (Window::DynList& d : w->dynLists)
        {
            auto items = Looks::ListNames(d.source);
            Var& v = GetVar(w, d.var);
            if (!v.dropdown || (items.size() == d.count && items == v.items)) continue;
            d.count = items.size();
            v.items = items;
            v.dropdown->SetItems(v.items);
        }
        for (Progress& b : w->bars)
        {
            const std::wstring v = Expand(w, Utf8ToWide(b.value));
            int value = _wtoi(v.c_str());
            if (value < 0) value = 0;
            if (b.max > 0 && value > b.max) value = b.max;
            const int px = b.max > 0 ? b.width * value / b.max : 0;
            const auto right = static_cast<int16_t>(b.left + px);
            if (b.fill->rect.right != right) b.fill->rect.right = right;
            const bool show = px > 0;
            if (b.fill->isVisible != show) b.fill->isVisible = show;
        }
    }
}

namespace RGWindows
{
    void OnPacket(const std::string& text, bool isSend)
    {
        if (isSend || g_windows.empty()) return;
        const size_t sp = text.find(' ');
        const std::string header = text.substr(0, sp);
        bool any = false;
        for (auto& [path, w] : g_windows) if (w) for (auto& [h, act] : w->onPacket) if (h == header) { any = true; break; }
        if (!any) return;
        // {p0} = header, {p1}.. = next fields
        g_packetTokens.clear();
        size_t at = 0;
        while (at <= text.size())
        {
            const size_t end = text.find(' ', at);
            if (end == std::string::npos) { g_packetTokens.push_back(text.substr(at)); break; }
            g_packetTokens.push_back(text.substr(at, end - at));
            at = end + 1;
        }
        for (auto& [path, w] : g_windows)
            if (w) for (auto& [h, act] : w->onPacket) if (h == header) Run(act);
        g_packetTokens.clear();
    }

    void SetDemo(bool on)
    {
        g_demo = on;
        g_sceneValues.clear();
        g_demoValues.clear();
        if (on)
        {
            std::wstring text;
            HANDLE f = CreateFileA(".\\RGData\\demo.json", GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
            if (f != INVALID_HANDLE_VALUE)
            {
                std::string raw(GetFileSize(f, nullptr), '\0');
                DWORD got = 0;
                ReadFile(f, raw.data(), static_cast<DWORD>(raw.size()), &got, nullptr);
                CloseHandle(f);
                json doc = json::parse(raw, nullptr, false, true);
                if (!doc.is_discarded() && doc.contains("values") && doc["values"].is_object())
                    for (auto& [k, v] : doc["values"].items()) if (v.is_string()) g_demoValues[Utf8ToWide(k)] = Lang::Tr(Utf8ToWide(v.get<std::string>()));
            }
            Extras::Toast(Lang::TrUtf8("Showcase mode: sample data in windows"));
        }
        else
        {
            for (auto& [path, w] : g_windows) ApplyLayout(w.get());
            if (g_themeBeforeScene != "-") { Looks::SetTheme(g_themeBeforeScene); g_themeBeforeScene = "-"; ReloadAll(); }
        }
        Logger::Log("[showcase] %s (%u values)", on ? "on" : "off", static_cast<unsigned>(g_demoValues.size()));
    }

    void Scene(const std::string& name)
    {
        if (!g_demo) SetDemo(true);
        HANDLE f = CreateFileA(".\\RGData\\scenes.json", GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (f == INVALID_HANDLE_VALUE) return;
        std::string raw(GetFileSize(f, nullptr), '\0');
        DWORD got = 0;
        ReadFile(f, raw.data(), static_cast<DWORD>(raw.size()), &got, nullptr);
        CloseHandle(f);
        json doc = json::parse(raw, nullptr, false, true);
        if (doc.is_discarded() || !doc.contains(name) || !doc[name].is_object()) return;
        const json& sc = doc[name];
        g_sceneValues.clear();
        if (sc.contains("values") && sc["values"].is_object())
            for (auto& [k, v] : sc["values"].items()) if (v.is_string()) g_sceneValues[Utf8ToWide(k)] = Lang::Tr(Utf8ToWide(v.get<std::string>()));
        // theme for the scene (the previous one returns afterwards)
        const std::string theme = sc.value("theme", std::string());
        if (!theme.empty() && g_themeBeforeScene == "-") g_themeBeforeScene = Looks::Theme();
        const std::string wanted = !theme.empty() ? theme : (g_themeBeforeScene == "-" ? Looks::Theme() : g_themeBeforeScene);
        if (theme.empty()) g_themeBeforeScene = "-";
        if (wanted != Looks::Theme())
        {
            Looks::SetTheme(wanted);
            ReloadAll();
            g_pendingScene = name;     // windows will be rebuilt - the scene places them after the rebuild
            return;
        }
        if (!g_root) return;
        const int sw = g_root->rect.right - g_root->rect.left, sh = g_root->rect.bottom - g_root->rect.top;
        std::set<std::string> show;
        if (sc.contains("show") && sc["show"].is_array()) for (const json& x : sc["show"]) if (x.is_string()) show.insert(x.get<std::string>());
        for (auto& [path, w] : g_windows)
        {
            if (!w || !w->frame || !w->autoVisible.empty()) continue;
            const bool inScene = sc.contains("windows") && sc["windows"].contains(w->id);
            w->frame->isVisible = inScene || show.count(w->id) > 0;
            w->shownAt = 0;
            if (!inScene) continue;
            const json& pos = sc["windows"][w->id];
            if (!pos.is_array() || pos.size() < 2) continue;
            const int ww = w->frame->rect.right - w->frame->rect.left, wh = w->frame->rect.bottom - w->frame->rect.top;
            int x = static_cast<int>(pos[0].get<double>() * sw), y = static_cast<int>(pos[1].get<double>() * sh);
            x = std::max(0, std::min(x, sw - ww)); y = std::max(0, std::min(y, sh - wh));
            MoveFrame(w.get(), static_cast<int16_t>(x), static_cast<int16_t>(y));
        }
        Logger::Log("[showcase] scene %s", name.c_str());
    }

    void Tutorial(const std::string& what)
    {
        if (g_tut.empty()) TutorialLoad();
        if (g_tut.empty()) { Extras::Toast(L"Missing RGData\\tutorial.json"); return; }
        if (what == "start") { g_tutActive = true; g_tutStep = 0; }
        else if (what == "next") { if (++g_tutStep >= static_cast<int>(g_tut.size())) Tutorial("end"); }
        else if (what == "prev") { if (g_tutStep > 0) g_tutStep--; }
        else if (what == "end")
        {
            g_tutActive = false; g_tutStep = 0;
            if (!g_char.empty()) WritePrivateProfileStringA(g_char.c_str(), "tutorial", "1", kChars);
        }
    }

    void HideAll()
    {
        for (auto& [path, w] : g_windows) if (w && w->frame && w->autoVisible.empty()) w->frame->isVisible = false;
    }

    void ReloadAll()
    {
        // rebuild all windows on the next scan (e.g. after a language change)
        g_stamps.clear();
    }

    void OnEvent(const std::string& name)
    {
        for (auto& [path, w] : g_windows)
        {
            if (!w) continue;
            for (const std::string& e : w->showOn) if (e == name && w->frame) { w->frame->isVisible = true; w->shownAt = GetTickCount(); }
            for (auto& [ev, act] : w->onEvent) if (ev == name) Run(act);
        }
    }

    void Tick(TLBSWidget* root, const TickContext& context, int mouseX, int mouseY)
    {
        if (!root) return;
        if (root != g_root || (!g_windows.empty() && root->childrenList &&
            root->childrenList->index_of(g_windows.begin()->second->frame) < 0))
        {
            // new game screen - rebuild everything
            g_root = root;
            for (auto& [path, w] : g_windows) if (w) g_retired.push_back(std::move(w));
            g_windows.clear();
            g_stamps.clear();
        }

        static DWORD lastScan = 0;
        const DWORD now = GetTickCount();
        if (now - lastScan >= 1000)
        {
            lastScan = now;
            ScanFolder();
            if (!g_pendingScene.empty()) { const std::string n = g_pendingScene; g_pendingScene.clear(); Scene(n); }
        }

        // character: load its layout (and language) once the name appears
        static DWORD lastChar = 0;
        if (now - lastChar >= 1000)
        {
            lastChar = now;
            std::wstring me;
            if (Tracker::Value(L"me", me) && me != L"?" && !me.empty() && Narrow(me) != g_char)
            {
                g_char = Narrow(me);
                g_savedCache.clear();
                char lang[16] = {};
                GetPrivateProfileStringA(g_char.c_str(), "lang", "", lang, sizeof(lang), kChars);
                if (lang[0] && Lang::Code() != lang && Lang::Set(lang))
                {
                    Collection::LoadNames(); Extras::ReloadNames(); RGWindows::ReloadAll();
                }
                else for (auto& [path, w] : g_windows) ApplyLayout(w.get());
                Logger::Log("[windows] character %s - layout loaded", g_char.c_str());
                // new character: the tutorial starts by itself (RGMod.ini [mod] tutorial_auto=1, up to level 15)
                std::wstring lvl;
                if (GetPrivateProfileIntA("mod", "tutorial_auto", 1, ".\\RGMod.ini") && GetPrivateProfileIntA(g_char.c_str(), "tutorial", 0, kChars) == 0 &&
                    Tracker::Value(L"level", lvl) && _wtoi(lvl.c_str()) <= 15)
                    RGWindows::Tutorial("start");
            }
        }
        static DWORD lastSave = 0;
        const bool saveNow = now - lastSave >= 3000;
        if (saveNow) lastSave = now;

        const bool focused = GameFocused();
        const bool admin = Extras::IsAdmin() || g_demo;
        for (auto& [path, w] : g_windows)
        {
            if (!w || !w->frame) continue;
            if (w->adminOnly && !admin) { w->frame->isVisible = false; continue; }
            if (w->hotkey.vk)
            {
                const bool down = KeyDown(w->hotkey);
                if (down && !w->hotkeyWas && focused) w->frame->isVisible = !w->frame->isVisible;
                w->hotkeyWas = down;
            }
            for (Window::Bind& b : w->binds)
            {
                const bool down = KeyDown(b.key);
                if (down && !b.was && focused) Run(b.act);
                b.was = down;
            }
            if (w->hideAfter && w->shownAt && w->frame->isVisible && now - w->shownAt >= w->hideAfter) { w->frame->isVisible = false; w->shownAt = 0; }
            if (!w->autoVisible.empty())
            {
                const std::wstring v = Expand(w.get(), w->autoVisible);
                const bool show = !v.empty() && v != L"0";
                if (show != w->frame->isVisible) { w->frame->isVisible = show; if (show) PlaceAnchored(w.get()); }
            }
            // autoSend: when the window opens and every "every" ms
            if (!w->autoPacket.empty() && w->frame->isVisible &&
                (!w->wasVisible || (w->autoEvery && now - w->autoLast >= w->autoEvery)))
            {
                w->autoLast = now;
                SendToServer(Narrow(Expand(w.get(), Utf8ToWide(w->autoPacket))));
            }
            if (w->frame->isVisible && !w->wasVisible) PlaceAnchored(w.get());
            w->wasVisible = w->frame->isVisible;
            if (saveNow && !g_demo) SaveLayout(w.get());
            if (!w->frame->isVisible) continue;
            w->raiser.Tick(w->frame, context);
            for (WidgetKit::Slider* s : w->sliders) s->Tick(context);
            for (auto& [name, v] : w->vars) if (v && v->dropdown) v->dropdown->Tick(context);
        }
        WatchDrag(mouseX, mouseY);
        Tracker::Tick(root, mouseX, mouseY);
        Extras::Tick();
        Looks::Tick(root, mouseX, mouseY);
        Workshop::Tick();
        Discord::Tick();
        g_mouseX = mouseX; g_mouseY = mouseY;
        for (auto& [path, w] : g_windows) if (w && w->frame && w->frame->isVisible && w->anchor == "mouse") PlaceAnchored(w.get());
        Snow(root);
        TutorialDraw(root);

        static DWORD lastRefresh = 0;
        if (now - lastRefresh >= 200)
        {
            lastRefresh = now;
            for (auto& [path, w] : g_windows) if (w && w->frame && w->frame->isVisible) Refresh(w.get());
        }
    }
}
