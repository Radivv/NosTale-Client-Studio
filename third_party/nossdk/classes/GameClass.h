#pragma once
#pragma pack(push)
#pragma pack()
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_map>

namespace GameClass {
    inline uintptr_t FindVTable(const char* Name) {
        const auto Base = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
        const auto* Dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(Base);
        const auto* Nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(Base + Dos->e_lfanew);
        const uintptr_t End = Base + Nt->OptionalHeader.SizeOfImage;
        const size_t Length = std::strlen(Name);
        if (!Length || Length > 255) return 0;
        std::string Short(1, static_cast<char>(Length));
        Short += Name;
        for (uintptr_t At = Base; At + Short.size() < End; At++) {
            if (std::memcmp(reinterpret_cast<const void*>(At), Short.data(), Short.size()) != 0) continue;
            for (uintptr_t Slot = Base + 0x20; Slot + 4 <= End; Slot += 4) {
                if (*reinterpret_cast<const uintptr_t*>(Slot) != At) continue;
                const uintptr_t VTable = Slot + 0x2C;
                if (*reinterpret_cast<const uintptr_t*>(VTable - 0x4C) == VTable) return VTable;
            }
        }
        return 0;
    }

    inline uintptr_t VTable(const char* Name) {
        static std::unordered_map<std::string, uintptr_t> Found;
        const auto It = Found.find(Name);
        if (It != Found.end()) return It->second;
        return Found[Name] = FindVTable(Name);
    }

    inline uintptr_t SelfSlot(const char* Name) {
        const uintptr_t Found = VTable(Name);
        return Found ? Found - 0x4C : 0;
    }
}

#pragma pack(pop)
