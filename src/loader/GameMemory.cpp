#include "GameMemory.h"
#include <Windows.h>
#include <cstdlib>
#include <cstring>
#include <new>

// The client has a wrapper function (cdecl):
//   55 8B EC 8B 45 08 85 C0 75 04 33 C0 5D C3 FF 15 [&FreeMem] 5D C3
// Delphi memory manager record: GetMem, FreeMem, ReallocMem, AllocMem...
// Intentionally no Logger and no allocation here - this runs before everything else.
namespace
{
    enum class Mode { Unknown, Game, Crt };
    Mode g_mode = Mode::Unknown;
    void* g_getMem = nullptr;
    void* g_freeMem = nullptr;

    bool InExe(const void* p, uintptr_t lo, uintptr_t hi)
    {
        return reinterpret_cast<uintptr_t>(p) >= lo && reinterpret_cast<uintptr_t>(p) < hi;
    }

    void Resolve()
    {
        g_mode = Mode::Crt;
        auto* base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
        if (!base) return;
        auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
        auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
        const uintptr_t lo = reinterpret_cast<uintptr_t>(base);
        const uintptr_t hi = lo + nt->OptionalHeader.SizeOfImage;
        static const uint8_t sig[] = { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08, 0x85, 0xC0, 0x75, 0x04, 0x33, 0xC0, 0x5D, 0xC3, 0xFF, 0x15 };
        auto* sec = IMAGE_FIRST_SECTION(nt);
        for (unsigned s = 0; s < nt->FileHeader.NumberOfSections; s++, sec++)
        {
            if (!(sec->Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
            uint8_t* p = base + sec->VirtualAddress;
            const size_t n = sec->Misc.VirtualSize;
            for (size_t i = 0; i + sizeof(sig) + 6 <= n; i++)
            {
                if (memcmp(p + i, sig, sizeof(sig)) != 0) continue;
                void** freeSlot = *reinterpret_cast<void***>(p + i + sizeof(sig));
                if (!InExe(freeSlot, lo, hi)) continue;
                void* freeMem = freeSlot[0];
                void* getMem = freeSlot[-1];
                if (!InExe(freeMem, lo, hi) || !InExe(getMem, lo, hi)) continue;
                g_getMem = getMem;
                g_freeMem = freeMem;
                g_mode = Mode::Game;
                return;
            }
        }
    }

    void* DelphiGetMem(size_t bytes)
    {
        void* fn = g_getMem;
        void* result = nullptr;
        __asm
        {
            mov eax, bytes
            call fn
            mov result, eax
        }
        return result;
    }

    void DelphiFreeMem(void* block)
    {
        void* fn = g_freeMem;
        __asm
        {
            mov eax, block
            call fn
        }
    }
}

namespace GameMemory
{
    void* Alloc(size_t size)
    {
        if (g_mode == Mode::Unknown) Resolve();
        if (size == 0) size = 1;
        if (g_mode == Mode::Game)
        {
            void* p = DelphiGetMem(size);
            if (p) memset(p, 0, size);
            return p;
        }
        return calloc(1, size);
    }

    void Free(void* p)
    {
        if (!p) return;
        if (g_mode == Mode::Game) DelphiFreeMem(p);
        else free(p);
    }

    bool UsingGameAllocator()
    {
        if (g_mode == Mode::Unknown) Resolve();
        return g_mode == Mode::Game;
    }
}

// The whole mod (std::string and std::vector too) uses game memory - one manager, no mix-ups.
void* operator new(size_t n) { void* p = GameMemory::Alloc(n); if (!p) throw std::bad_alloc(); return p; }
void* operator new[](size_t n) { void* p = GameMemory::Alloc(n); if (!p) throw std::bad_alloc(); return p; }
void* operator new(size_t n, const std::nothrow_t&) noexcept { return GameMemory::Alloc(n); }
void* operator new[](size_t n, const std::nothrow_t&) noexcept { return GameMemory::Alloc(n); }
void operator delete(void* p) noexcept { GameMemory::Free(p); }
void operator delete[](void* p) noexcept { GameMemory::Free(p); }
void operator delete(void* p, size_t) noexcept { GameMemory::Free(p); }
void operator delete[](void* p, size_t) noexcept { GameMemory::Free(p); }
