# Fixes compared to the original SDKs

The old NosTaleSDK (V1, client 3175) **did not start** on client 3263: the game crashed at launch and later froze on the server list.
Below is everything that had to change, in the order it was found. Every fix came from a log or from the client's code, not from guessing.

| # | Problem | Symptom | Fix | Where |
|---|---|---|---|---|
| 1 | The entry functions `ShowNostaleSplash`/`FreeNostaleSplash` were `naked` and jumped to a random place on return | the game did not start | plain functions with a proper return | `src/loader/main.cpp` |
| 2 | The client unloads `EWSF.EWS` after startup | the mod vanished mid-game | the DLL is pinned (`GET_MODULE_HANDLE_EX_FLAG_PIN`) | `src/loader/main.cpp` |
| 3 | The background throttling module asked Windows about the wrong window | stutter, disappearing GUI | module removed | — |
| 4 | In client 3263 every window (`TEWControlWidget`) is 8 bytes larger | memory errors, freeze on the server list | switched to the NosSDK layouts; 25 classes verified to the byte, see [CLIENT-3263.md](CLIENT-3263.md) | `third_party/nossdk` |
| 5 | Window fields started with random data; the game read them as another window's address (field `0xC0` in `TEWCustomFormWidget`) | lag, dozens of errors per second | everything the mod creates starts zeroed | `src/loader/GameMemory.cpp` |
| 6 | The mod allocated memory with `calloc`, but the game frees it with its own (Delphi) `FreeMem` | crash when closing the game | all of the mod's `new`/`delete` goes through the game's memory manager (found by pattern in the client) | `src/loader/GameMemory.cpp` |
| 7 | Strings passed to the game had the old 8-byte Delphi header; newer Delphi uses 12 bytes (code page, char size, ref count, length) | broken messages | 12-byte header, ref count -1 (constant string, never freed by the game) | `src/core/Api/Properties/Logical/String.h` |
| 8 | A string fed to the game was freed right after the call | risk of reading freed memory | the string stays in memory | `PacketManager.cpp` |
| 9 | No guard against empty packets and handler errors | possible game crash | `nullptr` checks and `try/catch` | `PacketManager.cpp` |
| 10 | The old SDK touched windows from a separate thread while a frame was being drawn | random hitches | everything runs on the game's main thread (`WH_GETMESSAGE` hook + a 33 ms alarm) | `src/loader/main.cpp` |
| 11 | The window was created on the login screen; the game deletes windows when the screen changes | freeze when moving to character select | windows are built after entering the game (`c_map`/`at` packet) and rebuilt after a screen change | `src/demo/Demo.cpp` |
| 12 | The item slot copied the image pointer of the dragged icon | double free, crash on exit | the slot gets its own copy of the image data | `src/demo/Demo.cpp` |
| 13 | A buffered log was lost when the game froze | no clue what happened | unbuffered log + memory fault records with registers and stack | `src/loader/Diag.cpp` |
| 14 | Discord SDK as a hard dependency | did not build without the Discord library | removed (Discord status now uses the local pipe, see [DISCORD.md](DISCORD.md)) | — |
| 15 | Newer MSVC no longer pulls in some STL headers indirectly | build errors | `RGForceInclude.h` | `src/core` |
| 16 | NosSDK: the window element list (`TList`) got a `VMT-0x4C` pointer instead of the real `TLBSWidgetList` VMT, and the list buffer came from `malloc` | crash when closing the game (jump to a random address in the list destructor) | real VMT and a buffer from game memory | `third_party/nossdk/classes/TList.h` |

Fixes 6, 12 and 16 were added on 8 December 2026 after crashes on game exit. Fix 6 is confirmed by the log from that day: the game got further and only failed on the list, which led to fix 16.
