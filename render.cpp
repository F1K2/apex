// game/render.cpp
#include "render.hpp"
#include "../Entity.hpp"
#include "ESP.hpp"
#include "Config.hpp"
#include "../globals.hpp"
#include <iostream>
#include <string>
#include <unordered_map>
#include <cmath>

// Définition des variables globales
uint64_t GameBase = 0;
HWND hwnd = 0;
Vector2 ScreenSize = {
    static_cast<float>(GetSystemMetrics(SM_CXSCREEN)),
    static_cast<float>(GetSystemMetrics(SM_CYSCREEN))
};
bool isRunning = true;
uint64_t cr3 = 0;  // Définition de cr3 ici

// Cache pour éviter de relire les noms à chaque frame
std::unordered_map<uint64_t, std::pair<std::string, float>> nameCache;
float nameCacheTimeout = 5.0f;

std::string GetPlayerNameCached(uint64_t Entity)
{
    if (Entity == 0)
        return "Unknown";

    float currentTime = GetTickCount64() / 1000.0f;

    auto it = nameCache.find(Entity);
    if (it != nameCache.end())
    {
        if (currentTime - it->second.second < nameCacheTimeout)
        {
            return it->second.first;
        }
    }

    try
    {
        int nameIndex = I::Read<int>(Entity + OFF_NameIndex);

        if (nameIndex < 1 || nameIndex > 10000)
        {
            nameCache[Entity] = { "Player", currentTime };
            return "Player";
        }

        uint64_t nameList = GameBase + OFF_NAME_LIST;
        uint64_t nameAddress = I::Read<uint64_t>(nameList + (static_cast<uint64_t>(nameIndex) * 0x10));

        if (nameAddress == 0)
        {
            nameCache[Entity] = { "Player", currentTime };
            return "Player";
        }

        char nameBuffer[128] = { 0 };
        I::ReadBytes(nameAddress, reinterpret_cast<unsigned char*>(nameBuffer), 127);
        nameBuffer[127] = '\0';

        std::string cleanName;
        for (int i = 0; i < 128 && nameBuffer[i] != '\0'; i++)
        {
            if (nameBuffer[i] >= 32 && nameBuffer[i] <= 126)
            {
                cleanName += nameBuffer[i];
            }
            else
            {
                break;
            }
        }

        if (cleanName.length() > 0 && cleanName.length() < 64)
        {
            nameCache[Entity] = { cleanName, currentTime };
            return cleanName;
        }
    }
    catch (...)
    {
        nameCache[Entity] = { "Error", currentTime };
        return "Error";
    }

    nameCache[Entity] = { "Player", currentTime };
    return "Player";
}

bool IsValidEnemy(uint64_t Entity, uint64_t LocalPlayer, int LocalTeam)
{
    if (Entity == 0 || LocalPlayer == 0)
        return false;

    if (Entity == LocalPlayer)
        return false;

    int EntityTeam = I::Read<int>(Entity + OFF_iTeamNum);

    if (!cfg.showTeammates && EntityTeam == LocalTeam)
        return false;

    int lifeState = I::Read<int>(Entity + OFF_lifeState);
    if (lifeState != 0)
        return false;

    return true;
}

void RenderESP()
{
    if (!cfg.enableESP)
        return;

    uint64_t viewRender = I::Read<uint64_t>(GameBase + OFF_VIEW_RENDER);
    if (!viewRender) return;

    uint64_t viewMatrix = I::Read<uint64_t>(viewRender + OFF_VIEW_MATRIX);
    if (!viewMatrix) return;

    Matrix m = I::Read<Matrix>(viewMatrix);

    uint64_t LocalPlayer = I::Read<uint64_t>(GameBase + OFF_LOCAL_PLAYER);
    if (!LocalPlayer) return;

    Vector3 LocalPos = { 0, 0, 0 };
    if (cfg.showDistance)
    {
        LocalPos = I::Read<Vector3>(LocalPlayer + OFF_VecAbsOrigin);
    }

    int LocalTeam = I::Read<int>(LocalPlayer + OFF_iTeamNum);

    ImDrawList* dL = ImGui::GetBackgroundDrawList();

    int playersDrawn = 0;
    for (int i = 0; i < cfg.maxPlayers && playersDrawn < cfg.maxPlayers; i++)
    {
        uint64_t Entity = GetEntityById(i, GameBase);
        if (Entity == 0)
            continue;

        if (!IsValidEnemy(Entity, LocalPlayer, LocalTeam))
            continue;

        Vector3 Position = I::Read<Vector3>(Entity + OFF_VecAbsOrigin);

        // Distance check
        if (cfg.distanceLimit && cfg.showDistance)
        {
            float distance = std::sqrt(
                std::pow(Position.x - LocalPos.x, 2) +
                std::pow(Position.y - LocalPos.y, 2) +
                std::pow(Position.z - LocalPos.z, 2)
            ) / 39.37f;

            if (distance > cfg.maxDistance)
                continue;
        }

        Vector3 HeadPosition = Position;
        HeadPosition.z += 70.0f;

        Vector3 ScreenPos = _WorldToScreen(Position, m, ScreenSize);
        Vector3 ScreenHeadPos = _WorldToScreen(HeadPosition, m, ScreenSize);

        if (ScreenPos.z <= 0.f || ScreenHeadPos.z <= 0.f)
            continue;

        float boxHeight = ScreenPos.y - ScreenHeadPos.y;
        float boxWidth = boxHeight * 0.4f;

        // Draw boxes
        if (cfg.showBoxes)
        {
            ESP::draw_cornered_box(
                static_cast<int>(ScreenHeadPos.x - (boxWidth / 2)),
                static_cast<int>(ScreenHeadPos.y),
                static_cast<int>(boxWidth),
                static_cast<int>(boxHeight),
                ImGui::ColorConvertFloat4ToU32(cfg.boxColor),
                static_cast<int>(cfg.boxThickness)
            );
        }

        // Draw head dot
        if (cfg.headdot)
        {
            ESP::draw_filled_circle(ScreenHeadPos.x, ScreenHeadPos.y, ImColor(255, 255, 255), 1.5f);
        }

        float centerX = ScreenHeadPos.x;
        float nameY = ScreenHeadPos.y - 15.0f;

        // Draw name
        if (cfg.showName)
        {
            std::string playerName = GetPlayerNameCached(Entity);
            ImVec2 textSize = ImGui::CalcTextSize(playerName.c_str());
            float textX = ScreenHeadPos.x - (textSize.x / 2.0f);
            ESP::DrawName(dL, textX, nameY, playerName.c_str());
        }

        // Draw health and shield bars
        if (cfg.showHealthBar || cfg.showShieldBar)
        {
            int health = I::Read<int>(Entity + OFF_iHealth);
            int maxHealth = I::Read<int>(Entity + OFF_iMaxHealth);
            int shield = I::Read<int>(Entity + OFF_shieldHealth);
            int maxShield = I::Read<int>(Entity + OFF_shieldHealthMax);

            float barWidth = boxWidth * 0.8f;
            float barHeight = 4.0f;
            float startX = centerX - (barWidth / 2);
            float currentY = nameY - 8;

            if (cfg.showHealthBar && health > 0)
            {
                ESP::DrawHealthShieldBar(
                    dL, startX, currentY, barWidth, barHeight,
                    static_cast<float>(health), static_cast<float>(maxHealth),
                    IM_COL32(0, 255, 0, 255),
                    IM_COL32(100, 100, 100, 255),
                    IM_COL32(30, 30, 30, 200)
                );
                currentY += barHeight + 1;
            }

            if (cfg.showShieldBar && shield > 0)
            {
                ESP::DrawHealthShieldBar(
                    dL, startX, currentY, barWidth, barHeight,
                    static_cast<float>(shield), static_cast<float>(maxShield),
                    IM_COL32(100, 200, 255, 255),
                    IM_COL32(80, 80, 80, 255),
                    IM_COL32(20, 20, 40, 200)
                );
            }
        }

        // Draw distance
        if (cfg.showDistance)
        {
            float distance = std::sqrt(
                std::pow(Position.x - LocalPos.x, 2) +
                std::pow(Position.y - LocalPos.y, 2) +
                std::pow(Position.z - LocalPos.z, 2)
            ) / 39.37f;

            ImVec2 textSize = ImGui::CalcTextSize("000.0m");
            float textX = ScreenPos.x - (textSize.x / 2.0f);
            float textY = ScreenPos.y + 5.0f;

            ESP::DrawDistance(dL, textX, textY, distance);
        }

        playersDrawn++;
    }
}