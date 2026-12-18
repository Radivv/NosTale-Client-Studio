// RG.LAB Demo - showcase window: controls, upgrading (simulation), live packets, game world.
// Windows: NosSDK + WidgetKit (bazizyon, MIT). Packets, fog, server: NosTaleSDK V1 (ApourtArtt, MIT), fixed for client 3263.
#include <Windows.h>
#include <string>
#include <vector>
#include <deque>
#include <map>
#include <mutex>
#include <cstdio>
#include <cstdlib>

#include "../core/Utils/Logger.h"
#include "../core/MemoryHelper/PatternScan.h"
#include "../core/Api/Managers/PacketManager/PacketManager.h"
#include "../core/Api/Managers/MapManager/ColorManager/ColorManager.h"
#include "../core/Api/Managers/ConnectionManager/ServChanManager/ServChanManager.h"

#include "WidgetKit.h"
#include "TEWLabel.h"
#include "TEWButtonWidget.h"
#include "TEWControlWidget.h"
#include "TEWCustomPanelWidget.h"
#include "TNTIconWidget.h"
#include "GameClass.h"

#include "Demo.h"
#include "Shared.h"
#include "../windows/WindowLoader.h"
#include "../features/Tracker.h"
#include "../features/Collection.h"
#include "../features/Extras.h"
#include "../features/Lang.h"
#include "../features/Looks.h"
#include "../features/Workshop.h"
#include "../features/Discord.h"
#include "../game/GameApi.h"

namespace RGShared
{
    // ---------- settings (RGMod.ini) ----------
    // Read from the file once per key (changes apply after a game restart).
    int Ini(const char* key, int def)
    {
        static std::map<std::string, int> cache;
        const auto it = cache.find(key);
        if (it != cache.end()) return it->second;
        const int value = GetPrivateProfileIntA("mod", key, def, ".\\RGMod.ini");
        cache[key] = value;
        Logger::Log("RGMod.ini %s = %d", key, value);
        return value;
    }

    // ---------- "host" for WidgetKit ----------
    uintptr_t ResolveVTable(const char* name) { return GameClass::VTable(name); }
    ModHost g_host{};

    // ---------- modules from the old SDK ----------
    PacketManager* g_packets = nullptr;
    ColorManager* g_colors = nullptr;
    ServChanManager* g_servChan = nullptr;
    bool g_packetsOk = false, g_colorsOk = false, g_servChanOk = false;
    uint8_t g_fogOriginal[4]{};

    // ---------- packets ----------
    struct RawPacket { std::string text; bool send; };
    std::mutex g_queueLock;
    std::deque<RawPacket> g_queue;

    void OnRawPacket(const char* text, bool isSend)
    {
        if (!text) return;
        std::lock_guard<std::mutex> lock(g_queueLock);
        if (g_queue.size() < 400) g_queue.push_back({ std::string(text).substr(0, 300), isSend });
    }

    std::vector<std::string> SplitSpaces(const std::string& s)
    {
        std::vector<std::string> out;
        size_t at = 0;
        while (at <= s.size())
        {
            const size_t end = s.find(' ', at);
            if (end == std::string::npos) { out.push_back(s.substr(at)); break; }
            out.push_back(s.substr(at, end - at));
            at = end + 1;
        }
        return out;
    }

    std::wstring Wide(const std::string& s)
    {
        if (s.empty()) return {};
        const int n = MultiByteToWideChar(1250, 0, s.data(), (int)s.size(), nullptr, 0);
        std::wstring w(n > 0 ? n : 0, L'\0');
        if (n > 0) MultiByteToWideChar(1250, 0, s.data(), (int)s.size(), w.data(), n);
        return w;
    }

    std::string Narrow(const std::wstring& w)
    {
        if (w.empty()) return {};
        const int n = WideCharToMultiByte(1250, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
        std::string s(n > 0 ? n : 0, '\0');
        if (n > 0) WideCharToMultiByte(1250, 0, w.data(), (int)w.size(), s.data(), n, nullptr, nullptr);
        return s;
    }

    // ---------- game state read from packets ----------
    bool g_inGame = false;
    long long g_gold = -1;
    int g_level = -1, g_jobLevel = -1;
    long long g_exp = -1;
    int g_mapId = -1;
    int g_posX = -1, g_posY = -1;
    std::string g_lastDrop;
    unsigned g_recvCount = 0, g_sendCount = 0;
    std::deque<std::string> g_lastPackets;

    void HandlePacket(const RawPacket& p)
    {
        if (p.send) g_sendCount++; else g_recvCount++;
        g_lastPackets.push_back(std::string(p.send ? "> " : "< ") + p.text.substr(0, 58));
        while (g_lastPackets.size() > 6) g_lastPackets.pop_front();

        const std::vector<std::string> t = SplitSpaces(p.text);
        if (t.empty()) return;
        const std::string& h = t[0];
        if (p.send)
        {
            if (h == "walk" && t.size() >= 3) { g_posX = atoi(t[1].c_str()); g_posY = atoi(t[2].c_str()); }
            return;
        }
        if (h == "gold" && t.size() >= 2) g_gold = atoll(t[1].c_str());
        else if (h == "lev" && t.size() >= 4) { g_level = atoi(t[1].c_str()); g_exp = atoll(t[2].c_str()); g_jobLevel = atoi(t[3].c_str()); }
        else if (h == "c_map" && t.size() >= 3) { g_mapId = atoi(t[2].c_str()); g_inGame = true; }
        else if (h == "at" && t.size() >= 5) { g_mapId = atoi(t[2].c_str()); g_posX = atoi(t[3].c_str()); g_posY = atoi(t[4].c_str()); g_inGame = true; }
        else if (h == "c_info") g_inGame = true;
        else if (h == "drop" && t.size() >= 6) g_lastDrop = "item no. " + t[1] + " x" + t[5] + " at tile " + t[3] + "," + t[4];
    }

    // ---------- root of the game's window tree ----------
    TLBSWidget* GetRoot()
    {
        static void* pattern = PatternScan(
            "\x83\x3d\x00\x00\x00\x00\x00\x74\x0a\xa1\x00\x00\x00\x00\xe8\x00\x00\x00\x00\xc3",
            "xx????xxxx????x????x", 2);
        if (!pattern) return nullptr;
        void** global = *reinterpret_cast<void***>(pattern);
        if (!global || IsBadReadPtr(global, 4)) return nullptr;
        auto* handler = static_cast<uint8_t*>(*global);
        if (!handler || IsBadReadPtr(handler, 0x10)) return nullptr;
        auto* root = *reinterpret_cast<TLBSWidget**>(handler + 0x0C);
        if (!root || IsBadReadPtr(root, sizeof(TLBSWidget))) return nullptr;
        return root;
    }

    // ---------- small helpers for building a window ----------
    void AddChild(TLBSWidget* parent, TLBSWidget* child)
    {
        if (!parent || !child || !parent->childrenList) return;
        child->parent = parent;
        parent->childrenList->push_back(child);
    }

    std::map<TEWLabel*, std::wstring> g_labelText;
    void SetLabel(TEWLabel* label, const std::wstring& text)
    {
        if (!label) return;
        auto it = g_labelText.find(label);
        if (it != g_labelText.end() && it->second == text) return;
        g_labelText[label] = text;
        label->SetText(text.empty() ? L" " : text.c_str());
    }

    TEWLabel* Label(TLBSWidget* parent, int16_t x, int16_t y, int16_t width, const wchar_t* text, uint8_t align)
    {
        TEWLabel* label = Widget::Create<TEWLabel>(&g_host);
        if (!label) return nullptr;
        label->rect = { x, y, static_cast<int16_t>(x + width), static_cast<int16_t>(y + 30) };
        label->textAlignment = align;
        label->pxPerLine = width;
        AddChild(parent, label);
        SetLabel(label, text ? text : L"");
        return label;
    }

    TEWControlWidget* Fill(TLBSWidget* parent, int16_t x, int16_t y, int16_t width, int16_t height, Color color)
    {
        TEWControlWidget* w = Widget::Create<TEWControlWidget>(&g_host);
        if (!w) return nullptr;
        w->isInteractable = false;
        delete[] w->imageData.atlasFrames;
        w->imageData.imageName = 1593835568;
        w->imageData.imageWidth = 512;
        w->imageData.imageHeight = 512;
        w->imageData.frameCount = 1;
        w->imageData.atlasFrames = new AtlasFrame[1]{ {510, 1, 1, 1} };
        w->currentImage = 0;
        w->color = color;
        w->rect = { x, y, static_cast<int16_t>(x + width), static_cast<int16_t>(y + height) };
        AddChild(parent, w);
        return w;
    }

    TEWButtonWidget* Button(TLBSWidget* parent, int16_t x, int16_t y, int16_t width, const wchar_t* caption,
                            WidgetKit::ClickFn onClick, void* argument)
    {
        TEWButtonWidget* b = Widget::Create<TEWButtonWidget>(&g_host);
        if (!b) return nullptr;
        b->rect.left = x;
        b->rect.top = y;
        b->UseHeaderLook();
        b->SetWidth(width);
        b->SetCaption(caption);
        WidgetKit::SetOnClick(b, onClick, argument);
        AddChild(parent, b);
        return b;
    }

    TLBSWidget* Page(TLBSWidget* window, int16_t width, int16_t height)
    {
        TLBSWidget* page = Widget::Create<TLBSWidget>(&g_host);
        if (!page) return nullptr;
        page->rect = { 12, 40, static_cast<int16_t>(width - 12), static_cast<int16_t>(height - 54) };
        AddChild(window, page);
        return page;
    }

    bool IsClass(const TLBSWidget* widget, const char* name)
    {
        if (!widget || !widget->vTable || IsBadReadPtr(reinterpret_cast<const void*>(widget->vTable - 0x2C), 4)) return false;
        const auto* className = *reinterpret_cast<const uint8_t**>(widget->vTable - 0x2C);
        const size_t length = strlen(name);
        return className && !IsBadReadPtr(className, length + 1) && className[0] == length && memcmp(className + 1, name, length) == 0;
    }

}

namespace
{
    using namespace RGShared;

    // ---------- window ----------
    constexpr int PageCount = 4;
    constexpr int16_t WinW = 440, WinH = 372;

    struct Ui
    {
        TLBSWidget* root = nullptr;
        TEWCustomPanelWidget* window = nullptr;
        WidgetKit::GameTab tabs[PageCount];
        TLBSWidget* pages[PageCount]{};
        int page = 0;
        WidgetKit::WindowRaiser raiser;

        // controls
        bool showBar = true;
        int sliderValue = 40;
        WidgetKit::Slider* slider = nullptr;
        WidgetKit::Dropdown* dropdown = nullptr;
        WidgetKit::EditBox edit{};
        TEWControlWidget* barBack = nullptr;
        TEWControlWidget* barFill = nullptr;
        TEWLabel* pickLabel = nullptr;

        // upgrading
        int successes = 0, failures = 0, destroyed = 0;
        TEWLabel* upStats = nullptr;
        TEWLabel* upResult = nullptr;
        TNTIconWidget* slotIcon = nullptr;
        TEWLabel* slotInfo = nullptr;
        Rect slotRect{};
        bool wasDragging = false;
        uint8_t dragFields[0xBC - 0x70]{};

        // packets
        TEWLabel* pkGold = nullptr;
        TEWLabel* pkLevel = nullptr;
        TEWLabel* pkDrop = nullptr;
        TEWLabel* pkCount = nullptr;
        TEWLabel* pkLines[6]{};

        // world
        TEWLabel* wdMap = nullptr;
        TEWLabel* wdPos = nullptr;
        TEWLabel* wdServer = nullptr;
    };
    Ui* g_ui = nullptr;

    void ShowPage(int index)
    {
        if (!g_ui) return;
        g_ui->page = index;
        for (int i = 0; i < PageCount; i++)
        {
            if (g_ui->pages[i]) g_ui->pages[i]->isVisible = (i == index);
            WidgetKit::SetGameTabOpen(g_ui->tabs[i], i == index);
        }
    }

    void __cdecl OnTab(void* argument) { ShowPage(static_cast<int>(reinterpret_cast<intptr_t>(argument))); }

    void InjectReceive(const std::string& text)
    {
        if (!g_packetsOk || !g_packets) return;
        Logger::Log("Feeding the game a packet: %.80s", text.c_str());
        g_packets->Receive(text);
    }

    // --- buttons ---
    void __cdecl OnHello(void*) { InjectReceive("info RG.LAB: module is running!"); }

    void __cdecl OnSendEdit(void*)
    {
        if (!g_ui || !g_ui->edit.Edit) return;
        std::string text = Narrow(g_ui->edit.Edit->GetText());
        if (text.empty()) text = "(empty slot)";
        InjectReceive("info " + text.substr(0, 80));
    }

    void __cdecl OnPick(void*, int index)
    {
        static const wchar_t* names[] = { L"Adventurer", L"Swordsman", L"Archer", L"Mage", L"Martial Artist" };
        if (g_ui && index >= 0 && index < 5) SetLabel(g_ui->pickLabel, std::wstring(L"Selected: ") + names[index]);
    }

    void __cdecl OnUpgrade(void* argument)
    {
        if (!g_ui) return;
        const int times = static_cast<int>(reinterpret_cast<intptr_t>(argument));
        int s = 0, f = 0, d = 0;
        for (int i = 0; i < times; i++)
        {
            const int roll = rand() % 100;
            if (roll < 40) s++; else if (roll < 80) f++; else d++;
        }
        g_ui->successes += s; g_ui->failures += f; g_ui->destroyed += d;
        wchar_t buf[160];
        swprintf(buf, 160, L"Last x%d:  success %d,  fail %d,  destroyed %d", times, s, f, d);
        SetLabel(g_ui->upResult, buf);
        swprintf(buf, 160, L"Total:  successes %d   fails %d   destroyed %d", g_ui->successes, g_ui->failures, g_ui->destroyed);
        SetLabel(g_ui->upStats, buf);
    }

    void __cdecl OnFakeGold(void*)
    {
        const long long base = g_gold >= 0 ? g_gold : 0;
        InjectReceive("gold " + std::to_string(base + 1000000) + " 0");
    }

    void __cdecl OnFog(void* argument)
    {
        if (!g_colorsOk || !g_colors) return;
        const int mode = static_cast<int>(reinterpret_cast<intptr_t>(argument));
        if (mode == 0)
        {
            if (const uintptr_t at = g_colors->FogAddress()) memcpy(reinterpret_cast<void*>(at), g_fogOriginal, 3);
        }
        else if (mode == 1) { g_colors->SetFogRed(255); g_colors->SetFogGreen(40); g_colors->SetFogBlue(40); }
        else { g_colors->SetFogRed(40); g_colors->SetFogGreen(255); g_colors->SetFogBlue(80); }
        Logger::Log("Fog: mode %d", mode);
    }

    // --- pages ---
    void BuildControls(Ui* ui, TLBSWidget* p)
    {
        Label(p, 4, 0, 400, L"Ready-made controls for building your own windows:");

        if (TLBSWidget* box = WidgetKit::CreateLabeledCheckbox(&g_host, 4, 30, L"Show progress bar", 220, &ui->showBar)) AddChild(p, box);

        Label(p, 4, 56, 120, L"Slider:");
        WidgetKit::Slider::Desc sd;
        sd.X = 70; sd.Y = 58; sd.Width = 200; sd.Min = 0; sd.Max = 100; sd.Step = 5;
        sd.Value = &ui->sliderValue; sd.ValueWidth = 50; sd.Suffix = L"%";
        ui->slider = WidgetKit::Slider::Create(&g_host, sd);
        if (ui->slider) AddChild(p, ui->slider->Widget());

        ui->barBack = Fill(p, 4, 92, 304, 16, Color(255, 20, 20, 20));
        ui->barFill = Fill(p, 6, 94, 120, 12, Color(255, 60, 200, 60));

        Label(p, 4, 150, 120, L"Text field:");
        ui->edit = WidgetKit::CreateEditBox(&g_host, 110, 150, 180, 22);
        if (ui->edit.Frame) AddChild(p, ui->edit.Frame);
        Button(p, 300, 152, 110, L"Show in game", &OnSendEdit);

        Button(p, 4, 190, 180, L"In-game message", &OnHello);

        ui->pickLabel = Label(p, 190, 118, 220, L"Selected: nothing");
        Label(p, 4, 118, 120, L"List:");
        WidgetKit::Dropdown::Desc dd;
        dd.X = 70; dd.Y = 120; dd.Width = 110; dd.VisibleRows = 5; dd.Placeholder = L"Class"; dd.Filterable = false;
        dd.OnPick = &OnPick;
        ui->dropdown = WidgetKit::Dropdown::Create(&g_host, dd);
        if (ui->dropdown)
        {
            ui->dropdown->SetItems({ L"Adventurer", L"Swordsman", L"Archer", L"Mage", L"Martial Artist" });
            AddChild(p, ui->dropdown->Widget());
        }
    }

    void BuildUpgrade(Ui* ui, TLBSWidget* p)
    {
        Label(p, 4, 0, 400, L"Specialist card  +5  →  +6     (simulation, nothing is sent to the server)");

        struct Row { const wchar_t* name; int percent; Color color; };
        const Row rows[3] = {
            { L"Success: 40%", 40, Color(255, 60, 200, 60) },
            { L"Fail: 40%", 40, Color(255, 60, 110, 230) },
            { L"Destroy: 20%", 20, Color(255, 220, 50, 50) },
        };
        for (int i = 0; i < 3; i++)
        {
            const auto y = static_cast<int16_t>(28 + i * 30);
            Label(p, 4, y, 200, rows[i].name);
            Fill(p, 4, static_cast<int16_t>(y + 18), 204, 8, Color(255, 20, 20, 20));
            Fill(p, 6, static_cast<int16_t>(y + 20), static_cast<int16_t>(rows[i].percent * 2), 4, rows[i].color);
        }

        Button(p, 240, 34, 80, L"Upgrade x1", &OnUpgrade, reinterpret_cast<void*>(static_cast<intptr_t>(1)));
        Button(p, 240, 58, 80, L"Upgrade x5", &OnUpgrade, reinterpret_cast<void*>(static_cast<intptr_t>(5)));
        Button(p, 240, 82, 80, L"Upgrade x10", &OnUpgrade, reinterpret_cast<void*>(static_cast<intptr_t>(10)));

        ui->upResult = Label(p, 4, 124, 400, L"Click “Upgrade” to roll a result.");
        ui->upStats = Label(p, 4, 144, 400, L"Total:  successes 0   fails 0   destroyed 0");

        if (Ini("items", 1))
        {
            Label(p, 60, 186, 340, L"Drag an item or a skill here:");
            Fill(p, 4, 180, 44, 44, Color(255, 200, 170, 60));
            Fill(p, 6, 182, 40, 40, Color(255, 25, 25, 30));
            ui->slotRect = { 4, 180, 48, 224 };
            ui->slotIcon = Widget::Create<TNTIconWidget>(&g_host);
            if (ui->slotIcon)
            {
                ui->slotIcon->rect = { 8, 184, 44, 220 };
                static_cast<TLBSWidget*>(ui->slotIcon)->isVisible = false;
                static_cast<TLBSWidget*>(ui->slotIcon)->isInteractable = false;
                AddChild(p, ui->slotIcon);
            }
            ui->slotInfo = Label(p, 60, 204, 340, L"(empty)");
        }
    }

    void BuildPackets(Ui* ui, TLBSWidget* p)
    {
        Label(p, 4, 0, 400, L"Live data read from server packets:");
        ui->pkGold = Label(p, 4, 22, 400, L"Gold: waiting for a packet...");
        ui->pkLevel = Label(p, 4, 40, 400, L"Level: waiting for a packet...");
        ui->pkDrop = Label(p, 4, 58, 400, L"Last drop: none");
        ui->pkCount = Label(p, 4, 76, 400, L"Packets: 0 received, 0 sent");
        for (int i = 0; i < 6; i++) ui->pkLines[i] = Label(p, 4, static_cast<int16_t>(100 + i * 16), 410, L"");
        Button(p, 4, 208, 150, L"In-game message", &OnHello);
        Button(p, 164, 208, 240, L"+1,000,000 gold (screen only)", &OnFakeGold);
    }

    void BuildWorld(Ui* ui, TLBSWidget* p)
    {
        Label(p, 4, 0, 400, L"Game world info:");
        ui->wdMap = Label(p, 4, 22, 400, L"Map: ?");
        ui->wdPos = Label(p, 4, 40, 400, L"Position: ?");
        ui->wdServer = Label(p, 4, 58, 400, L"Server and channel: ?");
        Label(p, 4, 96, 400, L"Map fog colour:");
        Button(p, 4, 120, 120, L"Red", &OnFog, reinterpret_cast<void*>(static_cast<intptr_t>(1)));
        Button(p, 134, 120, 120, L"Green", &OnFog, reinterpret_cast<void*>(static_cast<intptr_t>(2)));
        Button(p, 264, 120, 120, L"Normal", &OnFog, reinterpret_cast<void*>(static_cast<intptr_t>(0)));
        Label(p, 4, 160, 410, L"Drag the window with the mouse. The cross hides it, F10 shows it.");
    }

    Ui* BuildWindow(TLBSWidget* root)
    {
        Logger::Log("Building the RG.LAB Demo window...");
        auto* ui = new Ui();
        ui->root = root;

        const WidgetKit::WindowDesc desc{ WidgetKit::WindowStyle::Tabbed, 60, 120, WinW, WinH, L"RG.LAB Demo", true };
        ui->window = WidgetKit::CreateGameWindow(&g_host, desc);
        if (!ui->window) { Logger::Log("Could not create the window (class missing in the client)"); delete ui; return nullptr; }

        static const wchar_t* captions[PageCount] = { L"Controls", L"Upgrading", L"Packets", L"World" };
        for (int i = 0; i < PageCount; i++)
        {
            ui->pages[i] = Page(ui->window, WinW, WinH);
        }
        if (ui->pages[0]) BuildControls(ui, ui->pages[0]);
        if (ui->pages[1]) BuildUpgrade(ui, ui->pages[1]);
        if (ui->pages[2]) BuildPackets(ui, ui->pages[2]);
        if (ui->pages[3]) BuildWorld(ui, ui->pages[3]);
        for (int i = 0; i < PageCount; i++)
        {
            ui->tabs[i] = WidgetKit::CreateGameTab(&g_host, ui->window, i, PageCount, captions[i], &OnTab,
                                                   reinterpret_cast<void*>(static_cast<intptr_t>(i)));
        }

        AddChild(root, ui->window);
        Logger::Log("RG.LAB Demo window added to the game");
        return ui;
    }

    // ---------- item drag and drop ----------
    void WatchDrag(Ui* ui, int mouseX, int mouseY)
    {
        if (!ui->slotIcon || !ui->root || !ui->root->childrenList || !ui->root->childrenList->list) return;
        TLBSWidget* drag = nullptr;
        for (uint32_t i = 0; i < ui->root->childrenList->count; i++)
        {
            TLBSWidget* child = ui->root->childrenList->list[i];
            if (IsClass(child, "TNTDragIconWidget")) { drag = child; break; }
        }
        const bool dragging = drag && drag->isVisible;
        if (dragging)
        {
            if (!IsBadReadPtr(reinterpret_cast<uint8_t*>(drag) + 0x70, sizeof(ui->dragFields)))
                memcpy(ui->dragFields, reinterpret_cast<uint8_t*>(drag) + 0x70, sizeof(ui->dragFields));
        }
        else if (ui->wasDragging && ui->page == 1 && ui->window->isVisible)
        {
            int left = 0, top = 0;
            for (const TLBSWidget* at = ui->pages[1]; at; at = at->parent) { left += at->rect.left; top += at->rect.top; }
            if (mouseX >= left + ui->slotRect.left && mouseX < left + ui->slotRect.right &&
                mouseY >= top + ui->slotRect.top && mouseY < top + ui->slotRect.bottom)
            {
                const uint8_t kind = ui->dragFields[0xB4 - 0x70];
                const int16_t tab = *reinterpret_cast<const int16_t*>(ui->dragFields + (0xB6 - 0x70));
                const int16_t index = *reinterpret_cast<const int16_t*>(ui->dragFields + (0xB8 - 0x70));
                Logger::Log("Icon dropped: kind %d, tab %d, slot %d", kind, tab, index);
                auto* bytes = reinterpret_cast<uint8_t*>(ui->slotIcon);
                // Copy plain values only. The image pointer (0xB0) belongs to the game's icon -
                // sharing it caused a double free and a crash on game exit.
                // We get our own copy of the image data.
                memcpy(bytes + 0x70, ui->dragFields, 0x78 - 0x70);
                memcpy(bytes + 0x98, ui->dragFields + (0x98 - 0x70), 0xB0 - 0x98);
                memcpy(bytes + 0xB4, ui->dragFields + (0xB4 - 0x70), 0xBC - 0xB4);
                *reinterpret_cast<TNTIconWidget**>(bytes + 0x74) = ui->slotIcon;
                const auto* dragImage = *reinterpret_cast<uint8_t* const*>(ui->dragFields + (0xB0 - 0x70));
                if (dragImage && !IsBadReadPtr(dragImage, 0x24))
                {
                    auto* own = static_cast<uint8_t*>(::operator new(0x40)); // game memory, zeroed
                    memcpy(own, dragImage, 0x24);
                    *reinterpret_cast<uint8_t**>(bytes + 0xB0) = own; // keep the old image (something may still read it)
                }
                ui->slotIcon->resized = true;
                static_cast<TLBSWidget*>(ui->slotIcon)->isVisible = true;
                wchar_t buf[160];
                swprintf(buf, 160, L"Dropped: %ls, tab %d, slot %d",
                    kind == 2 ? L"item" : (kind == 3 ? L"skill" : L"other icon"), tab, index);
                SetLabel(ui->slotInfo, buf);
            }
        }
        ui->wasDragging = dragging;
    }

    // ---------- refreshing texts ----------
    void Refresh(Ui* ui)
    {
        wchar_t buf[200];
        if (ui->barFill)
        {
            const bool show = ui->showBar;
            if (ui->barFill->isVisible != show) ui->barFill->isVisible = show;
            if (ui->barBack && ui->barBack->isVisible != show) ui->barBack->isVisible = show;
            const auto right = static_cast<int16_t>(ui->barFill->rect.left + ui->sliderValue * 3);
            if (ui->barFill->rect.right != right) ui->barFill->rect.right = right;
        }

        if (g_gold >= 0) { swprintf(buf, 200, L"Gold: %lld", g_gold); SetLabel(ui->pkGold, buf); }
        if (g_level >= 0) { swprintf(buf, 200, L"Level: %d   (experience %lld),   job level: %d", g_level, g_exp, g_jobLevel); SetLabel(ui->pkLevel, buf); }
        if (!g_lastDrop.empty()) SetLabel(ui->pkDrop, L"Last drop: " + Wide(g_lastDrop));
        swprintf(buf, 200, L"Packets: %u received, %u sent", g_recvCount, g_sendCount);
        SetLabel(ui->pkCount, buf);
        for (int i = 0; i < 6; i++)
            SetLabel(ui->pkLines[i], i < (int)g_lastPackets.size() ? Wide(g_lastPackets[i]) : std::wstring());

        if (g_mapId >= 0) { swprintf(buf, 200, L"Map: number %d", g_mapId); SetLabel(ui->wdMap, buf); }
        if (g_posX >= 0) { swprintf(buf, 200, L"Position (last move): %d, %d", g_posX, g_posY); SetLabel(ui->wdPos, buf); }
        if (g_servChanOk && g_servChan)
        {
            swprintf(buf, 200, L"Server: %d    Channel: %d", g_servChan->GetServer() + 1, g_servChan->GetChannel() + 1);
            SetLabel(ui->wdServer, buf);
        }
    }
}

namespace RGDemo
{
    void OnGameReady()
    {
        g_host.ResolveVTable = &ResolveVTable;

        if (Ini("packets", 1))
        {
            g_packets = new PacketManager(PacketManagerConfig{});
            PacketManager::RawObserver = &OnRawPacket;
            g_packetsOk = g_packets->Initialize();
        }
        if (Ini("map", 1))
        {
            g_colors = new ColorManager(ColorManagerConfig{});
            g_colorsOk = g_colors->Initialize();
            if (g_colorsOk && g_colors->FogAddress() && !IsBadReadPtr(reinterpret_cast<void*>(g_colors->FogAddress()), 4))
                memcpy(g_fogOriginal, reinterpret_cast<void*>(g_colors->FogAddress()), 4);
            else g_colorsOk = false;
        }
        if (Ini("servchan", 1))
        {
            g_servChan = new ServChanManager(ServChanManagerConfig{});
            g_servChanOk = g_servChan->Initialize();
        }
        Logger::Log("Modules: packets=%d fog=%d server=%d", g_packetsOk, g_colorsOk, g_servChanOk);
        Lang::Init();
        Collection::Init();
        Extras::Init();
        Looks::Init();
        Discord::Init();
        Tracker::SetEventHandler([](const std::string& name) { RGWindows::OnEvent(name); });
        { int x = 0, y = 0; GameApi::PlayerPos(x, y); }   // looks up game functions and writes the result to the log
    }

    void Tick(int mouseX, int mouseY, float wheel)
    {
        // 1. queued packets
        std::deque<RawPacket> batch;
        {
            std::lock_guard<std::mutex> lock(g_queueLock);
            batch.swap(g_queue);
        }
        for (const RawPacket& p : batch)
        {
            HandlePacket(p);
            try
            {
                Tracker::OnPacket(p.text, p.send);
                Collection::OnPacket(p.text, p.send);
                Extras::OnPacket(p.text, p.send);
                Looks::OnPacket(p.text, p.send);
                Workshop::OnPacket(p.text, p.send);
                if (Ini("windows", 1)) RGWindows::OnPacket(p.text, p.send);
            }
            catch (const std::exception& e) { static int n = 0; if (n++ < 5) Logger::Log("Packet error: %s", e.what()); }
        }

        // 2. windows are built only in game (or right away when early=1 or packets are off)
        static int early = -1;
        if (early < 0) early = (Ini("early", 0) || !g_packetsOk) ? 1 : 0;
        TLBSWidget* root = GetRoot();
        if (!root || !root->childrenList) return;
        if (!g_inGame && !early) return;

        TickContext context{};
        context.isPlayerLoaded = g_inGame;
        context.mouseWheel = wheel;
        context.mouseX = mouseX;
        context.mouseY = mouseY;
        context.playerX = g_posX;
        context.playerY = g_posY;
        context.mapId = g_mapId;
        context.mapWidth = -1;
        context.mapHeight = -1;

        // 3. windows from RGWindows\*.json files
        if (Ini("windows", 1))
        {
            try { RGWindows::Tick(root, context, mouseX, mouseY); }
            catch (const std::exception& e) { static int n = 0; if (n++ < 3) Logger::Log("JSON window error: %s", e.what()); }
        }

        // 4. built-in RG.LAB Demo window
        if (!Ini("window", 1)) return;
        if (g_ui && (g_ui->root != root || root->childrenList->index_of(g_ui->window) < 0))
        {
            Logger::Log("The window left the game (screen change) - rebuilding");
            g_labelText.clear();
            g_ui = nullptr; // old widgets are left alone - the game may have freed them already
        }
        if (!g_ui)
        {
            static DWORD lastTry = 0;
            const DWORD now = GetTickCount();
            if (now - lastTry < 1500) return;
            lastTry = now;
            g_ui = BuildWindow(root);
            if (!g_ui) return;
            ShowPage(0);
        }

        // F10 shows and hides the demo window
        static bool f10Was = false;
        const bool f10 = (GetAsyncKeyState(VK_F10) & 0x8000) != 0;
        if (f10 && !f10Was)
        {
            DWORD pid = 0;
            GetWindowThreadProcessId(GetForegroundWindow(), &pid);
            if (pid == GetCurrentProcessId()) g_ui->window->isVisible = !g_ui->window->isVisible;
        }
        f10Was = f10;
        if (!g_ui->window->isVisible) return;

        g_ui->raiser.Tick(g_ui->window, context);
        if (g_ui->page == 0)
        {
            if (g_ui->slider) g_ui->slider->Tick(context);
            if (g_ui->dropdown) g_ui->dropdown->Tick(context);
        }
        if (Ini("items", 1)) WatchDrag(g_ui, mouseX, mouseY);

        static DWORD lastRefresh = 0;
        const DWORD now = GetTickCount();
        if (now - lastRefresh >= 200)
        {
            lastRefresh = now;
            Refresh(g_ui);
        }
    }
}

namespace RGShared
{
    ModHost* Host() { return &g_host; }

    GameState State()
    {
        GameState st;
        st.inGame = g_inGame;
        st.gold = g_gold;
        st.level = g_level;
        st.jobLevel = g_jobLevel;
        st.exp = g_exp;
        st.mapId = g_mapId;
        st.posX = g_posX;
        st.posY = g_posY;
        st.lastDrop = g_lastDrop;
        st.recvCount = g_recvCount;
        st.sendCount = g_sendCount;
        if (g_servChanOk && g_servChan) { st.server = g_servChan->GetServer() + 1; st.channel = g_servChan->GetChannel() + 1; }
        return st;
    }

    void Inject(const std::string& packet) { InjectReceive(packet); }

    void SendToServer(const std::string& packet)
    {
        if (!g_packetsOk || !g_packets) return;
        Logger::Log("Sending to the server: %.80s", packet.c_str());
        g_packets->Send(packet);
    }

    bool FogDefault(int& r, int& g, int& b)
    {
        if (!g_colorsOk) return false;
        b = g_fogOriginal[0]; g = g_fogOriginal[1]; r = g_fogOriginal[2];
        return true;
    }

    bool SetFog(int r, int g, int b)
    {
        if (!g_colorsOk || !g_colors) return false;
        if (r < 0) { if (const uintptr_t at = g_colors->FogAddress()) memcpy(reinterpret_cast<void*>(at), g_fogOriginal, 3); return true; }
        g_colors->SetFogRed(static_cast<uint8_t>(r)); g_colors->SetFogGreen(static_cast<uint8_t>(g)); g_colors->SetFogBlue(static_cast<uint8_t>(b));
        return true;
    }
}
