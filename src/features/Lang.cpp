#include "Lang.h"
#include "../core/Utils/Logger.h"

#include <Windows.h>
#include <map>
#include <cstdlib>

#pragma warning(push, 0)
#include "nlohmann/json.hpp"
#pragma warning(pop)

using json = nlohmann::json;

namespace
{
    std::string g_code = "en";
    std::map<std::wstring, std::wstring> g_strings;
    std::vector<std::wstring> g_tips;
    std::wstring g_name = L"English";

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

    bool Load(const std::string& code)
    {
        std::string text;
        if (!ReadAll(".\\RGLang\\" + code + ".json", text)) return false;
        json doc = json::parse(text, nullptr, false, true);
        if (doc.is_discarded() || !doc.is_object()) { Logger::Log("[lang] bad JSON %s", code.c_str()); return false; }
        g_strings.clear(); g_tips.clear();
        g_name = Utf8(doc.value("name", code));
        if (doc.contains("strings") && doc["strings"].is_object())
            for (auto& [k, v] : doc["strings"].items()) if (v.is_string()) g_strings[Utf8(k)] = Utf8(v.get<std::string>());
        if (doc.contains("tips") && doc["tips"].is_array())
            for (const json& t : doc["tips"]) if (t.is_string()) g_tips.push_back(Utf8(t.get<std::string>()));
        Logger::Log("[lang] %s: %u strings, %u tips", code.c_str(), static_cast<unsigned>(g_strings.size()), static_cast<unsigned>(g_tips.size()));
        return true;
    }
}

namespace Lang
{
    void Init()
    {
        char buf[16] = {};
        GetPrivateProfileStringA("mod", "lang", "en", buf, sizeof(buf), ".\\RGMod.ini");
        if (!Set(buf)) Set("en");
    }

    const std::string& Code() { return g_code; }
    std::wstring Name() { return g_name; }

    bool Set(const std::string& code)
    {
        if (code.empty()) return false;
        if (!Load(code))
        {
            if (code != "en") return false;
            g_strings.clear(); g_tips.clear(); g_name = L"English";
        }
        g_code = code;
        WritePrivateProfileStringA("mod", "lang", code.c_str(), ".\\RGMod.ini");
        return true;
    }

    std::wstring Tr(const std::wstring& text)
    {
        if (text.empty() || g_strings.empty()) return text;
        auto it = g_strings.find(text);
        return it == g_strings.end() ? text : it->second;
    }

    std::wstring TrUtf8(const char* utf8) { return Tr(Utf8(utf8)); }

    std::wstring Tip()
    {
        if (g_tips.empty()) return L"";
        return g_tips[static_cast<size_t>(rand()) % g_tips.size()];
    }

    std::vector<std::string> Available()
    {
        std::vector<std::string> out{ "en" };
        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA(".\\RGLang\\*.json", &fd);
        if (h == INVALID_HANDLE_VALUE) return out;
        do
        {
            std::string n = fd.cFileName;
            n = n.substr(0, n.size() - 5);
            if (n != "en") out.push_back(n);
        } while (FindNextFileA(h, &fd));
        FindClose(h);
        return out;
    }
}
