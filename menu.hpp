// overlay/Menu.hpp
#pragma once
#include "../OS-ImGui/imgui/imgui.h"
#include "../game/Config.hpp"
#include "../globals.hpp"
#include <chrono>
#include <vector>
#include <string>
#include <mutex>

namespace Menu
{
    static std::mutex& GetLogMutex() {
        static std::mutex m;
        return m;
    }

    static std::vector<std::string>& GetLogBuffer() {
        static std::vector<std::string> logs;
        return logs;
    }

    inline void AddLog(const std::string& msg)
    {
        std::lock_guard<std::mutex> lock(GetLogMutex());
        auto& logs = GetLogBuffer();
        logs.push_back(msg);
        if (logs.size() > 200)
            logs.erase(logs.begin());
    }

    inline std::vector<std::string> GetLogs()
    {
        std::lock_guard<std::mutex> lock(GetLogMutex());
        return GetLogBuffer();
    }

    inline float GetFPS()
    {
        static auto last = std::chrono::steady_clock::now();
        static int frames = 0;
        static float fps = 0.0f;

        frames++;
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration<float>(now - last).count();

        if (elapsed >= 0.25f) {
            fps = frames / elapsed;
            frames = 0;
            last = now;
        }
        return fps;
    }

    inline void HandleInput()
    {
        static bool insertDown = false;
        bool pressed = (GetAsyncKeyState(VK_INSERT) & 0x8000) != 0;

        if (pressed && !insertDown) {
            cfg.showMenu = !cfg.showMenu;
            AddLog("[Menu] Toggled: " + std::string(cfg.showMenu ? "ON" : "OFF"));
        }
        insertDown = pressed;

        if (GetAsyncKeyState(VK_END) & 1) {
            isRunning = false;
            AddLog("[Menu] END → Exit");
        }
    }

    inline void Draw()
    {
        if (!cfg.showMenu) return;

        ImGui::SetNextWindowSize(ImVec2(560, 620), ImGuiCond_FirstUseEver);
        ImGui::Begin("Apex ESP Tool", &cfg.showMenu, ImGuiWindowFlags_NoCollapse);

        ImGui::TextColored(ImVec4(1, 0.6f, 0, 1), "APEX LEGENDS ESP");
        ImGui::Separator();

        if (ImGui::BeginTabBar("Tabs"))
        {
            if (ImGui::BeginTabItem("ESP"))
            {
                ImGui::Checkbox("Enable ESP", &cfg.enableESP);
                ImGui::Spacing();

                ImGui::Text("Visual Options:");
                ImGui::Checkbox("Boxes", &cfg.showBoxes);
                ImGui::Checkbox("Name", &cfg.showName);
                ImGui::Checkbox("Head Dot", &cfg.headdot);
                ImGui::Checkbox("Health Bar", &cfg.showHealthBar);
                ImGui::Checkbox("Shield Bar", &cfg.showShieldBar);
                ImGui::Checkbox("Distance", &cfg.showDistance);

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Text("Filters:");
                ImGui::Checkbox("Show Spectators", &cfg.showSpectators);
                ImGui::Checkbox("Show Teammates", &cfg.showTeammates);

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Text("Box Settings:");
                ImGui::ColorEdit4("Box Color", (float*)&cfg.boxColor);
                ImGui::SliderFloat("Thickness", &cfg.boxThickness, 0.5f, 5.0f);

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Text("Performance:");
                ImGui::Checkbox("Distance Limit", &cfg.distanceLimit);
                if (cfg.distanceLimit)
                    ImGui::SliderFloat("Max Distance", &cfg.maxDistance, 50, 1000, "%.0fm");
                ImGui::SliderInt("Max Players", &cfg.maxPlayers, 10, 100);

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Debug"))
            {
                ImGui::Text("System Information:");
                ImGui::Separator();
                ImGui::Text("Game Base: 0x%llX", GameBase);
                ImGui::Text("HWND: 0x%p", hwnd);
                ImGui::Text("Screen: %.0fx%.0f", ScreenSize.x, ScreenSize.y);
                ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
                ImGui::Text("ImGui FPS: %.1f", GetFPS());

                ImGui::Spacing();
                ImGui::Separator();

                if (ImGui::Button("Toggle Menu [INSERT]"))
                    cfg.showMenu = !cfg.showMenu;
                ImGui::SameLine();
                if (ImGui::Button("Exit [END]"))
                    isRunning = false;

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Text("Console Logs:");

                static bool autoScroll = true;
                ImGui::Checkbox("Auto-scroll", &autoScroll);

                ImGui::BeginChild("Log", ImVec2(0, 200), true);
                for (const auto& log : GetLogs())
                    ImGui::TextWrapped("%s", log.c_str());
                if (autoScroll)
                    ImGui::SetScrollHereY(1.0f);
                ImGui::EndChild();

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("About"))
            {
                ImGui::TextColored(ImVec4(0, 1, 0, 1), "Apex Legends External ESP");
                ImGui::Separator();
                ImGui::Text("Version: 1.0.0");
                ImGui::Text("Build: Release");
                ImGui::Spacing();

                ImGui::TextWrapped("This is an external ESP overlay for Apex Legends using driver-based memory reading.");
                ImGui::Spacing();

                ImGui::Text("Controls:");
                ImGui::BulletText("INSERT - Toggle menu");
                ImGui::BulletText("END - Exit program");

                ImGui::Spacing();
                ImGui::TextColored(ImVec4(1, 0, 0, 1), "Warning:");
                ImGui::TextWrapped("Use at your own risk. This tool is for educational purposes only.");

                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1),
            "FPS: %.1f | Press INSERT to hide", GetFPS());

        ImGui::End();
    }
}