#include "ui/Theme.hpp"

#include <imgui.h>

namespace trainer::ui {

void applyTheme(float scale) {
    ImGuiStyle style;
    ImGui::StyleColorsDark(&style);
    style.WindowRounding = 8.0f;
    style.ChildRounding = 6.0f;
    style.FrameRounding = 5.0f;
    style.PopupRounding = 6.0f;
    style.GrabRounding = 4.0f;
    style.TabRounding = 5.0f;
    style.WindowPadding = {14, 12};
    style.FramePadding = {10, 6};
    style.ItemSpacing = {10, 8};
    style.WindowBorderSize = 1.0f;

    ImVec4* c = style.Colors;
    const ImVec4 bg{0.07f, 0.08f, 0.10f, 0.96f};
    const ImVec4 panel{0.11f, 0.12f, 0.15f, 1.0f};
    const ImVec4 accent{0.35f, 0.63f, 0.94f, 1.0f};
    const ImVec4 accentHover{0.45f, 0.70f, 0.98f, 1.0f};
    c[ImGuiCol_WindowBg] = bg;
    c[ImGuiCol_ChildBg] = panel;
    c[ImGuiCol_PopupBg] = {0.09f, 0.10f, 0.13f, 0.98f};
    c[ImGuiCol_Border] = {0.22f, 0.24f, 0.29f, 1.0f};
    c[ImGuiCol_FrameBg] = {0.15f, 0.16f, 0.20f, 1.0f};
    c[ImGuiCol_FrameBgHovered] = {0.19f, 0.21f, 0.26f, 1.0f};
    c[ImGuiCol_FrameBgActive] = {0.22f, 0.25f, 0.31f, 1.0f};
    c[ImGuiCol_TitleBg] = bg;
    c[ImGuiCol_TitleBgActive] = {0.10f, 0.11f, 0.14f, 1.0f};
    c[ImGuiCol_Button] = {0.18f, 0.20f, 0.25f, 1.0f};
    c[ImGuiCol_ButtonHovered] = {0.24f, 0.33f, 0.46f, 1.0f};
    c[ImGuiCol_ButtonActive] = accent;
    c[ImGuiCol_Header] = {0.20f, 0.28f, 0.40f, 1.0f};
    c[ImGuiCol_HeaderHovered] = {0.25f, 0.35f, 0.50f, 1.0f};
    c[ImGuiCol_HeaderActive] = accent;
    c[ImGuiCol_CheckMark] = accentHover;
    c[ImGuiCol_SliderGrab] = accent;
    c[ImGuiCol_SliderGrabActive] = accentHover;
    c[ImGuiCol_Separator] = {0.22f, 0.24f, 0.29f, 1.0f};
    c[ImGuiCol_Text] = {0.92f, 0.93f, 0.95f, 1.0f};
    c[ImGuiCol_TextDisabled] = {0.55f, 0.58f, 0.63f, 1.0f};

    style.ScaleAllSizes(scale);
    ImGui::GetStyle() = style;
    ImGui::GetStyle().FontScaleMain = scale;
}

} // namespace trainer::ui
