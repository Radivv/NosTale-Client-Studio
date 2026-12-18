#pragma once
// RG: atrapa - ModContract.h potrzebuje tylko tych typow (ImGui nie jest uzywane).
#include <cstddef>
struct ImGuiContext;
typedef void* (*ImGuiMemAllocFunc)(size_t sz, void* user_data);
typedef void (*ImGuiMemFreeFunc)(void* ptr, void* user_data);
