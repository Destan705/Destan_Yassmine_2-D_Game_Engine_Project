#include "stats_panel.h"
#include "editor_layout.h"
#include "editor_theme.h"
#include "imgui.h"
#include <cstdio>

void StatsPanel::draw(const StatsSnapshot& stats) {
    if (ImGui::Begin("Statistics", nullptr, EditorLayout::panelFlags)) {
        auto row = [](const char* label, const char* value) {
            const float valueX = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(value).x;
            ImGui::TextDisabled("%s", label);
            if (valueX > ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x) {
                ImGui::SameLine(valueX);
            }
            ImGui::TextUnformatted(value);
        };
        char value[48] = {};
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, ImGui::GetFontSize() * 0.26f));
        if (stats.fps) { std::snprintf(value, sizeof(value), "%.1f", *stats.fps); }
        row("FPS", stats.fps ? value : "-");
        if (stats.averageFrameTimeMs) { std::snprintf(value, sizeof(value), "%.2f ms", *stats.averageFrameTimeMs); }
        row("Frame time", stats.averageFrameTimeMs ? value : "-");
        ImGui::Separator();
        auto count = [&](const char* label, std::size_t number) {
            std::snprintf(value, sizeof(value), "%zu", number);
            row(label, value);
        };
        count("Entities", stats.entityCount);
        count("Colliders", stats.validColliderCount);
        count("Overlaps", stats.overlapPairCount);
        count("Textures", stats.cachedTextureCount);
        count("Sprites drawn", stats.spriteDrawCount);
        ImGui::PopStyleVar();
    }
    ImGui::End();
}
