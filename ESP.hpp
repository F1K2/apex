#pragma once
#include "../OS-ImGui/imgui/imgui.h"
#include <algorithm>

namespace ESP {
 inline void draw_cornered_box(int x, int y, int w, int h, const ImColor color, int thickness)
 {
	 ImGui::GetForegroundDrawList()->AddLine(ImVec2(x, y), ImVec2(x, y + (h / 3)), color, thickness);
	 ImGui::GetForegroundDrawList()->AddLine(ImVec2(x, y), ImVec2(x + (w / 3), y), color, thickness);
	 ImGui::GetForegroundDrawList()->AddLine(ImVec2(x + w - (w / 3), y), ImVec2(x + w, y), color, thickness);
	 ImGui::GetForegroundDrawList()->AddLine(ImVec2(x + w, y), ImVec2(x + w, y + (h / 3)), color, thickness);
	 ImGui::GetForegroundDrawList()->AddLine(ImVec2(x, y + h - (h / 3)), ImVec2(x, y + h), color, thickness);
	 ImGui::GetForegroundDrawList()->AddLine(ImVec2(x, y + h), ImVec2(x + (w / 3), y + h), color, thickness);
	 ImGui::GetForegroundDrawList()->AddLine(ImVec2(x + w - (w / 3), y + h), ImVec2(x + w, y + h), color, thickness);
	 ImGui::GetForegroundDrawList()->AddLine(ImVec2(x + w, y + h - (h / 3)), ImVec2(x + w, y + h), color, thickness);
 }

 inline void draw_filled_circle(float x, float y, ImColor color, float radius) 
 {
	 ImGui::GetBackgroundDrawList()->AddCircleFilled(ImVec2(x, y), radius, color);
	 return;
 }

 inline void DrawHealthShieldBar(ImDrawList* drawList, float x, float y, float width, float height, float value, float maxValue, ImU32 colorFull, ImU32 colorEmpty, ImU32 bgColor)
 {
	 float fill = (value > 0) ? (value / maxValue) : 0.0f;
	 fill = std::clamp(fill, 0.0f, 1.0f);

	 // Fond
	 drawList->AddRectFilled(ImVec2(x, y), ImVec2(x + width, y + height), bgColor, 1.0f);

	 // Remplissage
	 if (fill > 0)
	 {
		 ImU32 fillColor = colorFull;
		 if (fill < 0.3f) fillColor = IM_COL32(255, 50, 50, 255);
		 else if (fill < 0.6f) fillColor = IM_COL32(255, 200, 0, 255);
		 drawList->AddRectFilled(ImVec2(x, y), ImVec2(x + width * fill, y + height), fillColor, 1.0f);
	 }

	 // Bordure
	 drawList->AddRect(ImVec2(x, y), ImVec2(x + width, y + height), IM_COL32(0, 0, 0, 200), 1.0f, 0, 1.0f);
 }

 inline void DrawDistance(ImDrawList* dL, float x, float y, float distance)
 {
 if (!dL) return;
 char buf[64];
 int len = sprintf_s(buf, "%.1fm", distance);
 dL->AddText(ImVec2(x, y), IM_COL32(255,255,255,255), buf);
 }

 inline void DrawName(ImDrawList* dL, float x, float y, const char* name)
 {
	 if (!dL || !name) return;

	 // Dessiner un contour noir pour une meilleure lisibilité
	 dL->AddText(ImVec2(x - 1, y), IM_COL32(0, 0, 0, 255), name);
	 dL->AddText(ImVec2(x + 1, y), IM_COL32(0, 0, 0, 255), name);
	 dL->AddText(ImVec2(x, y - 1), IM_COL32(0, 0, 0, 255), name);
	 dL->AddText(ImVec2(x, y + 1), IM_COL32(0, 0, 0, 255), name);

	 // Dessiner le texte principal en blanc
	 dL->AddText(ImVec2(x, y), IM_COL32(255, 255, 255, 255), name);
 }
}
