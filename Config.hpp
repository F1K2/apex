// game/Config.hpp
#pragma once
#include "../OS-ImGui/imgui/imgui.h"

struct Config {
    // Menu
    bool showMenu = true;

    // ESP Features
    bool enableESP = true;
    bool showBoxes = true;
    bool showName = true;
    bool headdot = true;
    bool showHealthBar = true;
    bool showShieldBar = true;
    bool showDistance = true;
    bool showSpectators = false;
    bool showTeammates = false;

    // Visual Settings
    ImVec4 boxColor = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
    float boxThickness = 2.0f;

    // Distance Settings
    bool distanceLimit = true;
    float maxDistance = 300.0f;
    int maxPlayers = 60;
};

// Global config instance
inline Config cfg;