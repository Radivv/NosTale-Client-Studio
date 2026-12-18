#include "GameApi.h"
#include "../core/Utils/Logger.h"

#include <Windows.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <algorithm>

// Memory layout (client 3263):
// TSceneManager: +0x10 monster list, +0x14 NPC list (NosSDK says 0x08/0x0C - shifted),
// +0x20 map grid, +0x30 my character, +0x6C camera
// map object: +0x04 type, +0x08 id, +0x0C x, +0x0E y, +0x33 != 0 and +0xA9 != 4 = targetable,
// +0x164 owner (-1 = regular NPC, otherwise pet/partner)
// camera: +0x2E8 rotation (NosSDK calls it Horizontal), +0x2EC horizontal rotation (NosSDK: Vertical), +0x2F0 zoom
// rotation damper: +0x14 current angle, +0x58 min, +0x5C max, +0x60 default
namespace
{
    bool g_init = false;
    uintptr_t g_moveFn = 0, g_rotateFn = 0, g_stopFn = 0, g_selectFn = 0, g_talkFn = 0, g_talkOwner = 0;
    uintptr_t g_sceneMatch = 0, g_pomMatch = 0;

    uintptr_t Find(const uint8_t* pattern, const char* mask, ptrdiff_t offset)
    {
        const auto base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
        const auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
        const auto* nt = reinterpret_cast<IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
        const size_t size = nt->OptionalHeader.SizeOfImage, len = strlen(mask);
        for (size_t i = 0; i + len <= size; i++)
        {
            size_t j = 0;
            for (; j < len; j++) if (mask[j] == 'x' && base[i + j] != pattern[j]) break;
            if (j == len) return reinterpret_cast<uintptr_t>(base + i) + offset;
        }
        return 0;
    }

    void Init()
    {
        if (g_init) return;
        g_init = true;
        const uint8_t move[] = { 0x6A,0x01,0x33,0xC9,0x8B,0x55,0xFC,0xA1,0,0,0,0,0xE8,0,0,0,0 };
        if (const uintptr_t m = Find(move, "xxxxxxxx????x????", 0x0C)) g_moveFn = m + 5 + *reinterpret_cast<int32_t*>(m + 1);
        const uint8_t rot[] = { 0x55,0x8B,0xEC,0x51,0xD9,0x40,0x60,0xD8,0x40,0x10,0x0F,0xBE,0x50,0x1C };
        g_rotateFn = Find(rot, "xxxxxxxxxxxxxx", 0);
        const uint8_t stop[] = { 0x80,0x78,0x14,0x00,0x74,0x1A,0x8B,0x15,0,0,0,0,0x8B,0x12,0x33,0xC9,0x89,0x4A,0x48 };
        g_stopFn = Find(stop, "xxxxxxxx????xxxxxxx", 0);
        const uint8_t sel[] = { 0x8B,0x50,0x28,0x8A,0x40,0x2C,0xE8,0,0,0,0,0x8B,0x15,0,0,0,0,0x8B,0x12,0x92,0xE8 };
        g_selectFn = Find(sel, "xxxxxxx????xx????xxxx", 0);
        const uint8_t talk[] = { 0x55,0x8B,0xEC,0x33,0xC9,0x51,0x51,0x51,0x51,0x51,0x51,0x53,0x8B,0xDA,0x33,0xC0,0x55,0x68,0,0,0,0,0x64,0xFF,0x30,0x64,0x89,0x20,0x8B,0xC3,0xE8,0,0,0,0,0x84,0xC0,0x0F,0x84,0,0,0,0,0x8B,0xC3,0xE8,0,0,0,0,0x84,0xC0,0x74 };
        g_talkFn = Find(talk, "xxxxxxxxxxxxxxxxxx????xxxxxxxxx????xxxx????xxx????xxx", 0);
        const uint8_t owner[] = { 0xA1,0,0,0,0,0x8B,0x00,0x8B,0xD6,0xE8,0,0,0,0,0xC6,0x45,0x14,0x00 };
        if (const uintptr_t m = Find(owner, "x????xxxxx????xxxx", 1)) g_talkOwner = *reinterpret_cast<uintptr_t*>(m);
        const uint8_t scene[] = { 0xA1,0,0,0,0,0,0,0,0,0x58,0,0x0F,0x84,0xBF };
        g_sceneMatch = Find(scene, "x????????xxxxx", 1);
        const uint8_t pom[] = { 0x50,0x6A,0,0x6A,0,0x6A,0,0x6A,0,0x6A,0,0x6A,0,0x33,0xD2,0x33,0xC0,0xE8,0,0,0,0,0x8B,0xD0,0xA1,0,0,0,0 };
        g_pomMatch = Find(pom, "xx?x?x?x?x?x?xxxxx????xxx????", 0x19);
        Logger::Log("[game] %s", GameApi::Status().c_str());
    }

    template <class T> bool Readable(T p, size_t n) { return p && !IsBadReadPtr(reinterpret_cast<const void*>(p), n); }

    uint8_t* Scene()
    {
        Init();
        if (!g_sceneMatch) return nullptr;
        const uintptr_t global = *reinterpret_cast<uintptr_t*>(g_sceneMatch);
        if (!Readable(global, 4)) return nullptr;
        const uintptr_t holder = *reinterpret_cast<uintptr_t*>(global);
        if (!Readable(holder, 4)) return nullptr;
        auto* scene = *reinterpret_cast<uint8_t**>(holder);
        return Readable(scene, 0xA0) ? scene : nullptr;
    }

    uintptr_t PlayerObjManager()
    {
        Init();
        if (!g_pomMatch) return 0;
        // three pointer levels, as in ControllerSupport (GetPlayerObjManagerPtr)
        const uintptr_t p1 = *reinterpret_cast<uintptr_t*>(g_pomMatch);
        if (!Readable(p1, 4)) return 0;
        const uintptr_t p2 = *reinterpret_cast<uintptr_t*>(p1);
        if (!Readable(p2, 4)) return 0;
        const uintptr_t p3 = *reinterpret_cast<uintptr_t*>(p2);
        return Readable(p3, 4) ? p3 : 0;
    }

    uint8_t* Me()
    {
        uint8_t* s = Scene();
        if (!s) return nullptr;
        auto* me = *reinterpret_cast<uint8_t**>(s + 0x30);
        return Readable(me, 0x10) ? me : nullptr;
    }

    struct ObjList { uintptr_t vt; uint8_t** items; uint32_t count; };

    uint8_t* Nearest(uint32_t listOffset, int maxDistance, bool npcOnly)
    {
        uint8_t* s = Scene(); uint8_t* me = Me();
        if (!s || !me) return nullptr;
        auto* list = *reinterpret_cast<ObjList**>(s + listOffset);
        if (!Readable(list, sizeof(ObjList)) || !list->items || list->count > 4096 || !Readable(list->items, list->count * 4)) return nullptr;
        const int mx = *reinterpret_cast<uint16_t*>(me + 0x0C), my = *reinterpret_cast<uint16_t*>(me + 0x0E);
        uint8_t* best = nullptr; double bd = maxDistance;
        for (uint32_t i = 0; i < list->count; i++)
        {
            uint8_t* e = list->items[i];
            if (!Readable(e, 0x168) || e[0x33] == 0 || e[0xA9] == 4) continue;
            if (npcOnly && *reinterpret_cast<int32_t*>(e + 0x164) != -1) continue;
            const double d = std::hypot(*reinterpret_cast<uint16_t*>(e + 0x0C) - mx, *reinterpret_cast<uint16_t*>(e + 0x0E) - my);
            if (d <= bd) { bd = d; best = e; }
        }
        return best;
    }

    uint8_t* Damper(uint32_t offset)
    {
        uint8_t* s = Scene();
        if (!s) return nullptr;
        auto* cam = *reinterpret_cast<uint8_t**>(s + 0x6C);
        if (!Readable(cam, 0x2F8)) return nullptr;
        auto* d = *reinterpret_cast<uint8_t**>(cam + offset);
        return Readable(d, 0x64) ? d : nullptr;
    }

    __declspec(noinline) bool Rotate(uint8_t* damper, float delta)
    {
        if (!damper || !g_rotateFn) return false;
        uintptr_t fn = g_rotateFn;
        __asm
        {
            push delta
            mov eax, damper
            call fn
        }
        return true;
    }
}

namespace GameApi
{
    std::string Status()
    {
        char b[256];
        snprintf(b, sizeof(b), "game functions: walk=%d rotate=%d stop=%d target=%d talk=%d/%d scene=%d character=%d",
            g_moveFn != 0, g_rotateFn != 0, g_stopFn != 0, g_selectFn != 0, g_talkFn != 0, g_talkOwner != 0, g_sceneMatch != 0, g_pomMatch != 0);
        return b;
    }

    bool PlayerPos(int& x, int& y)
    {
        uint8_t* me = Me();
        if (!me) return false;
        x = *reinterpret_cast<uint16_t*>(me + 0x0C);
        y = *reinterpret_cast<uint16_t*>(me + 0x0E);
        return true;
    }

    __declspec(noinline) bool TargetNearestMonster(int maxDistance)
    {
        uint8_t* e = Nearest(0x10, maxDistance, false);
        if (!e || !g_selectFn) return false;
        struct Ref { char pad[0x28]; uint32_t id; uint8_t type; char pad2[3]; } ref{};
        ref.id = *reinterpret_cast<uint32_t*>(e + 0x08);
        ref.type = e[0x04];
        Ref* self = &ref;
        uintptr_t fn = g_selectFn;
        __asm
        {
            mov eax, self
            call fn
        }
        return true;
    }

    __declspec(noinline) bool TalkNearestNpc(int maxDistance)
    {
        uint8_t* npc = Nearest(0x14, maxDistance, true);
        if (!npc || !g_talkFn || !g_talkOwner) return false;
        const uintptr_t holder = *reinterpret_cast<uintptr_t*>(g_talkOwner);
        if (!Readable(holder, 4)) return false;
        const uintptr_t owner = *reinterpret_cast<uintptr_t*>(holder);
        if (!owner) return false;
        uintptr_t fn = g_talkFn;
        __asm
        {
            mov eax, owner
            mov edx, npc
            call fn
        }
        return true;
    }

    __declspec(noinline) bool WalkTo(int x, int y)
    {
        Init();
        uint8_t* s = Scene(); uint8_t* me = Me();
        const uintptr_t pom = PlayerObjManager();
        if (!g_moveFn || !s || !me || !pom) return false;
        // as in ControllerSupport: walk to the last walkable tile on the line
        auto* grid = *reinterpret_cast<uint8_t**>(s + 0x20);
        if (Readable(grid, 4))
        {
            const int w = *reinterpret_cast<int16_t*>(grid), h = *reinterpret_cast<int16_t*>(grid + 2);
            const uint8_t* cells = grid + 4;
            const int fx = *reinterpret_cast<uint16_t*>(me + 0x0C), fy = *reinterpret_cast<uint16_t*>(me + 0x0E);
            const int steps = std::max(std::abs(x - fx), std::abs(y - fy));
            int i = steps;
            for (; i > 0; i--)
            {
                const int cx = fx + (x - fx) * i / steps, cy = fy + (y - fy) * i / steps;
                if (cx >= 0 && cy >= 0 && cx < w && cy < h && Readable(cells + cy * w + cx, 1) && cells[cy * w + cx] == 0) { x = cx; y = cy; break; }
            }
            if (i == 0) return false;
        }
        uint32_t pos = (static_cast<uint32_t>(y & 0xFFFF) << 16) | static_cast<uint32_t>(x & 0xFFFF);
        uintptr_t fn = g_moveFn;
        uintptr_t self = pom;
        __asm
        {
            push 1
            xor ecx, ecx
            mov edx, pos
            mov eax, self
            call fn
        }
        return true;
    }

    __declspec(noinline) bool Stop()
    {
        const uintptr_t pom = PlayerObjManager();
        if (!g_stopFn || !pom) return false;
        uintptr_t fn = g_stopFn;
        uintptr_t self = pom;
        __asm
        {
            mov eax, self
            call fn
        }
        return true;
    }

    bool CameraRotate(float delta) { Init(); return Rotate(Damper(0x2EC), delta); }
    bool CameraTilt(float delta) { Init(); return Rotate(Damper(0x2E8), delta); }
    bool CameraZoom(float delta) { Init(); return Rotate(Damper(0x2F0), delta); }

    bool CameraSetZoomLimit(float maxValue)
    {
        uint8_t* d = Damper(0x2F0);
        if (!d) return false;
        float* mn = reinterpret_cast<float*>(d + 0x58);
        float* mx = reinterpret_cast<float*>(d + 0x5C);
        Logger::Log("[game] zoom: was min %.2f max %.2f, setting max %.2f", *mn, *mx, maxValue);
        if (maxValue > *mn) *mx = maxValue;
        return true;
    }

    bool CameraValue(const std::string& key, float& out)
    {
        uint8_t* zoom = Damper(0x2F0);
        uint8_t* yaw = Damper(0x2EC);
        if (key == "cam_zoom" && zoom) { out = *reinterpret_cast<float*>(zoom + 0x14); return true; }
        if (key == "cam_zoom_min" && zoom) { out = *reinterpret_cast<float*>(zoom + 0x58); return true; }
        if (key == "cam_zoom_max" && zoom) { out = *reinterpret_cast<float*>(zoom + 0x5C); return true; }
        if (key == "cam_yaw" && yaw) { out = *reinterpret_cast<float*>(yaw + 0x60) + *reinterpret_cast<float*>(yaw + 0x14); return true; }
        return false;
    }
}
