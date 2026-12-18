#include "Discord.h"
#include "Tracker.h"
#include "../demo/Shared.h"
#include "../core/Utils/Logger.h"

#include <Windows.h>
#include <string>
#include <mutex>
#include <thread>
#include <ctime>

#pragma warning(push, 0)
#include "nlohmann/json.hpp"
#pragma warning(pop)

using json = nlohmann::json;

namespace
{
    const char* kIni = ".\\RGMod.ini";

    std::string g_appId;
    std::wstring g_detailsTpl, g_stateTpl, g_largeText;
    std::string g_largeImage, g_buttonLabel, g_buttonUrl;
    long long g_start = 0;

    std::mutex g_lock;
    std::string g_pending;     // ready activity JSON to send
    bool g_dirty = false;

    std::wstring IniW(const char* key, const char* def)
    {
        char buf[512] = {};
        GetPrivateProfileStringA("discord", key, def, buf, sizeof(buf), kIni);
        // RGMod.ini may be UTF-8 or cp1250
        const int len = static_cast<int>(strlen(buf));
        const int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, buf, len, nullptr, 0);
        if (n <= 0) return RGShared::Wide(buf);
        std::wstring w(n, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, buf, len, w.data(), n);
        return w;
    }
    std::string IniA(const char* key, const char* def)
    {
        char buf[512] = {};
        GetPrivateProfileStringA("discord", key, def, buf, sizeof(buf), kIni);
        return buf;
    }

    std::string ToUtf8(const std::wstring& w)
    {
        if (w.empty()) return "";
        const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
        std::string s(n, '\0');
        WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
        return s;
    }

    // {key} -> value from Tracker::Value (same data as in windows)
    std::wstring Expand(const std::wstring& tpl)
    {
        std::wstring out;
        for (size_t i = 0; i < tpl.size();)
        {
            if (tpl[i] == L'{')
            {
                const size_t e = tpl.find(L'}', i);
                if (e != std::wstring::npos)
                {
                    std::wstring v;
                    if (Tracker::Value(tpl.substr(i + 1, e - i - 1), v)) out += v;
                    i = e + 1;
                    continue;
                }
            }
            out += tpl[i++];
        }
        return out;
    }

    // ---------- sender thread ----------
    bool WriteFrame(HANDLE pipe, int op, const std::string& body)
    {
        std::string frame(8 + body.size(), '\0');
        const int len = static_cast<int>(body.size());
        memcpy(frame.data(), &op, 4);
        memcpy(frame.data() + 4, &len, 4);
        memcpy(frame.data() + 8, body.data(), body.size());
        DWORD written = 0;
        return WriteFile(pipe, frame.data(), static_cast<DWORD>(frame.size()), &written, nullptr) && written == frame.size();
    }

    bool ReadFrame(HANDLE pipe)
    {
        int header[2] = {};
        DWORD got = 0;
        if (!ReadFile(pipe, header, 8, &got, nullptr) || got != 8 || header[1] < 0 || header[1] > 65536) return false;
        std::string body(header[1], '\0');
        return header[1] == 0 || (ReadFile(pipe, body.data(), header[1], &got, nullptr) && got == static_cast<DWORD>(header[1]));
    }

    HANDLE Connect()
    {
        for (int i = 0; i < 10; i++)
        {
            const std::string name = "\\\\.\\pipe\\discord-ipc-" + std::to_string(i);
            HANDLE h = CreateFileA(name.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
            if (h == INVALID_HANDLE_VALUE) continue;
            const std::string hello = json{ { "v", 1 }, { "client_id", g_appId } }.dump();
            if (WriteFrame(h, 0, hello) && ReadFrame(h)) { Logger::Log("[discord] connected (%s)", name.c_str()); return h; }
            CloseHandle(h);
        }
        return INVALID_HANDLE_VALUE;
    }

    void Worker()
    {
        HANDLE pipe = INVALID_HANDLE_VALUE;
        int nonce = 0;
        for (;;)
        {
            Sleep(2000);
            std::string activity;
            {
                std::lock_guard<std::mutex> l(g_lock);
                if (!g_dirty) continue;
                activity = g_pending;
            }
            if (pipe == INVALID_HANDLE_VALUE) { pipe = Connect(); if (pipe == INVALID_HANDLE_VALUE) { Sleep(28000); continue; } }
            json msg = { { "cmd", "SET_ACTIVITY" }, { "nonce", std::to_string(++nonce) },
                         { "args", { { "pid", static_cast<int>(GetCurrentProcessId()) }, { "activity", json::parse(activity, nullptr, false) } } } };
            if (WriteFrame(pipe, 1, msg.dump()) && ReadFrame(pipe))
            {
                std::lock_guard<std::mutex> l(g_lock);
                if (g_pending == activity) g_dirty = false;
            }
            else { CloseHandle(pipe); pipe = INVALID_HANDLE_VALUE; }
        }
    }
}

namespace Discord
{
    void Init()
    {
        g_appId = IniA("app_id", "");
        if (g_appId.empty() || GetPrivateProfileIntA("discord", "enabled", 1, kIni) == 0)
        {
            Logger::Log("[discord] off (no app_id in RGMod.ini [discord])");
            return;
        }
        g_detailsTpl = IniW("details", "Level {level} - {map_name}");
        g_stateTpl = IniW("state", "Playing on RG.LAB");
        g_largeImage = IniA("large_image", "logo");
        g_largeText = IniW("large_text", "RG.LAB");
        g_buttonLabel = ToUtf8(IniW("button_label", "").substr(0, 30));
        g_buttonUrl = IniA("button_url", "");
        g_start = static_cast<long long>(time(nullptr));
        std::thread(Worker).detach();
    }

    void Tick()
    {
        if (g_appId.empty()) return;
        static DWORD last = 0;
        const DWORD now = GetTickCount();
        if (now - last < 5000) return;
        last = now;
        std::wstring me;
        if (!Tracker::Value(L"me", me) || me == L"?") return;   // not in game yet
        json a = { { "details", ToUtf8(Expand(g_detailsTpl).substr(0, 100)) },
                   { "state", ToUtf8(Expand(g_stateTpl).substr(0, 100)) },
                   { "timestamps", { { "start", g_start } } } };
        if (!g_largeImage.empty()) a["assets"] = { { "large_image", g_largeImage }, { "large_text", ToUtf8(Expand(g_largeText).substr(0, 100)) } };
        if (!g_buttonLabel.empty() && g_buttonUrl.rfind("http", 0) == 0) a["buttons"] = json::array({ { { "label", g_buttonLabel }, { "url", g_buttonUrl } } });
        std::string s;
        try { s = a.dump(); } catch (...) { return; }
        std::lock_guard<std::mutex> l(g_lock);
        if (s != g_pending) { g_pending = s; g_dirty = true; }
    }
}
