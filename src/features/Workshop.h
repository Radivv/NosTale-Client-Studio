#pragma once
#include <string>

// Windows "like on other servers": upgrade manager, SP card perfection, equipment betting.
// The server always decides the result; the mod shows windows, animations and results. Packets: docs/SERVER-PACKETS.md
namespace Workshop
{
    void OnPacket(const std::string& text, bool isSend);
    void Tick();
    void SpinFortune();                     // action "wheel_spin"
    bool Value(const std::wstring& key, std::wstring& out);
}
