#pragma once
#include <imgui.h>
#include <imgui_impl_dx12.h>

#include <windows.h>

struct ID3D12GraphicsCommandList;

namespace trainer::render::ImGuiLayer {

// All functions run on the render thread inside the Present hook and take the
// shared ImGui mutex (WndProc input also takes it).
bool initBackends(HWND hwnd, ImGui_ImplDX12_InitInfo& info);
void shutdownBackends();
// Menu open or HUD enabled (otherwise the overlay issues no draws at all).
bool wantsToDraw();
// NewFrame + menu + HUD + Render. Returns false if there is nothing to draw.
bool buildFrame(float width, float height);
void renderDrawData(ID3D12GraphicsCommandList* list);

} // namespace trainer::render::ImGuiLayer
