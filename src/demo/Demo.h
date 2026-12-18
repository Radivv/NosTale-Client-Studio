#pragma once
#include <Windows.h>
// RG.LAB Demo: showcase window for client modding features.
namespace RGDemo
{
    void OnGameReady();                       // called once when the game has loaded (main thread)
    void Tick(int mouseX, int mouseY, float wheel); // called ~30 times/s from the game's main thread
}
