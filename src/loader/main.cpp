// RG.LAB Demo - DLL entry (EWSF.EWS). The game calls ShowNostaleSplash / FreeNostaleSplash.
#include <Windows.h>
#include <windowsx.h>
#include <new>
#include <cstdlib>
#include "../core/Utils/Logger.h"
#include "Diag.h"
#include "GameMemory.h"
#include "../demo/Demo.h"

namespace
{
    HHOOK g_hook = nullptr;
    DWORD g_mainThreadId = 0;
    volatile LONG g_ready = 0;
    int g_mouseX = 0, g_mouseY = 0;
    float g_wheel = 0.0f;
    DWORD g_lastTick = 0;
    bool g_busy = false;
    bool g_firstTickLogged = false;

    void SafeTick(float wheel)
    {
        try
        {
            if (!g_firstTickLogged) { g_firstTickLogged = true; Logger::Log("First tick on game thread %lu", (unsigned long)GetCurrentThreadId()); }
            RGDemo::Tick(g_mouseX, g_mouseY, wheel);
        }
        catch (...)
        {
            static int shown = 0;
            if (shown++ < 3) Logger::Log("C++ exception in Tick");
        }
    }

    // Runs on the game's main thread, between frames - a safe place to change windows.
    LRESULT CALLBACK GetMsgProc(int code, WPARAM wp, LPARAM lp)
    {
        if (code == HC_ACTION && wp == PM_REMOVE)
        {
            const MSG* m = reinterpret_cast<const MSG*>(lp);
            if (m->message == WM_MOUSEMOVE) { g_mouseX = GET_X_LPARAM(m->lParam); g_mouseY = GET_Y_LPARAM(m->lParam); }
            else if (m->message == WM_MOUSEWHEEL) { g_wheel += GET_WHEEL_DELTA_WPARAM(m->wParam) / 120.0f; }

            if (g_ready && !g_busy)
            {
                const DWORD now = GetTickCount();
                if (now - g_lastTick >= 30)
                {
                    g_busy = true;
                    g_lastTick = now;
                    const float wheel = g_wheel;
                    g_wheel = 0.0f;
                    SafeTick(wheel);
                    g_busy = false;
                }
            }
        }
        return CallNextHookEx(g_hook, code, wp, lp);
    }

    // Alarm clock: keeps the tick running even when the game gets no window messages.
    DWORD WINAPI Pump(LPVOID)
    {
        for (;;)
        {
            Sleep(33);
            if (g_ready) PostThreadMessageW(g_mainThreadId, WM_NULL, 0, 0);
        }
    }
}

extern "C" __declspec(dllexport) void* ShowNostaleSplash()
{
    // The game unloads this file after startup - we pin the DLL so it stays in memory.
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
        reinterpret_cast<LPCWSTR>(&ShowNostaleSplash), &self);

    Logger::Load();
    Logger::IndentModuleName("   ");
    g_mainThreadId = GetCurrentThreadId();
    Logger::Log("=== RG.LAB Demo start, main thread %lu ===", (unsigned long)g_mainThreadId);
    RGDiagStart(g_mainThreadId);
    Logger::Log("Memory: %s", GameMemory::UsingGameAllocator() ? "game manager (Delphi)" : "FALLBACK calloc - pattern not found!");
    return nullptr;
}

extern "C" __declspec(dllexport) bool FreeNostaleSplash()
{
    if (!g_mainThreadId) return true;
    try { RGDemo::OnGameReady(); }
    catch (...) { Logger::Log("C++ exception in OnGameReady"); }

    g_hook = SetWindowsHookExW(WH_GETMESSAGE, GetMsgProc, nullptr, g_mainThreadId);
    Logger::Log("Message hook: %s", g_hook ? "OK" : "ERROR");
    CloseHandle(CreateThread(nullptr, 0, Pump, nullptr, 0, nullptr));
    InterlockedExchange(&g_ready, 1);
    return true;
}

BOOL APIENTRY DllMain(HMODULE, DWORD, LPVOID)
{
    return TRUE;
}
