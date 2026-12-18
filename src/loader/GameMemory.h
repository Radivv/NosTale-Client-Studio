#pragma once
#include <cstddef>

// Memory from the game's (Delphi) memory manager. Everything the mod creates for the game
// (windows, lists, image frames) must come from here, because the game frees it
// with its own FreeMem. Otherwise the game crashes while cleaning up windows (e.g. on exit).
namespace GameMemory
{
    void* Alloc(size_t size);   // always zeroed
    void Free(void* p);
    bool UsingGameAllocator();  // false = fallback to plain calloc (pattern not found)
}
