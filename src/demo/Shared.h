#pragma once
// Shared helpers for building windows and reading game state (used by the demo and JSON windows).
#include <Windows.h>
#include <string>
#include <cstdint>
#include "WidgetKit.h"
#include "TEWLabel.h"
#include "TEWButtonWidget.h"
#include "TEWControlWidget.h"
#include "TEWCustomPanelWidget.h"

namespace RGShared
{
    struct GameState
    {
        bool inGame = false;
        long long gold = -1;
        int level = -1, jobLevel = -1;
        long long exp = -1;
        int mapId = -1, posX = -1, posY = -1;
        std::string lastDrop;
        unsigned recvCount = 0, sendCount = 0;
        int server = -1, channel = -1;
    };

    ModHost* Host();
    int Ini(const char* key, int def);
    std::wstring Wide(const std::string& s);       // cp1250 -> UTF-16
    std::string Narrow(const std::wstring& w);     // UTF-16 -> cp1250

    TLBSWidget* GetRoot();
    void AddChild(TLBSWidget* parent, TLBSWidget* child);
    void SetLabel(TEWLabel* label, const std::wstring& text);
    TEWLabel* Label(TLBSWidget* parent, int16_t x, int16_t y, int16_t width, const wchar_t* text, uint8_t align = 1);
    TEWControlWidget* Fill(TLBSWidget* parent, int16_t x, int16_t y, int16_t width, int16_t height, Color color);
    TEWButtonWidget* Button(TLBSWidget* parent, int16_t x, int16_t y, int16_t width, const wchar_t* caption,
                            WidgetKit::ClickFn onClick, void* argument = nullptr);
    TLBSWidget* Page(TLBSWidget* window, int16_t width, int16_t height);
    bool IsClass(const TLBSWidget* widget, const char* name);

    GameState State();
    void Inject(const std::string& packet);       // a packet "from the server", delivered to the game only
    void SendToServer(const std::string& packet); // packet to the server
    bool FogDefault(int& r, int& g, int& b);   // map fog colour before any change
    bool SetFog(int r, int g, int b);             // r < 0 = original colour
}
