// game/render.hpp
#pragma once
#include "../Structs.hpp"
#include "../OS-ImGui/imgui/imgui.h"
#include <string>

// Forward declarations
struct Config;

// Function declarations
void RenderESP();
std::string GetPlayerNameCached(uint64_t Entity);
bool IsValidEnemy(uint64_t Entity, uint64_t LocalPlayer, int LocalTeam);