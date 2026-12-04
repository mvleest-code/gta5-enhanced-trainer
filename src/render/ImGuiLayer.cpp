#include "render/ImGuiLayer.hpp"

#include "core/App.hpp"
#include "core/Logger.hpp"
#include "hud/HudEditor.hpp"
#include "hud/HudManager.hpp"
#include "input/InputManager.hpp"
#include "ui/Theme.hpp"
#include "ui/TrainerMenu.hpp"

#include <imgui_impl_win32.h>

#include <filesystem>

namespace trainer::render::ImGuiLayer {
namespace {
bool gBackendsReady = false;
float gAppliedScale = -1.0f;
std::string gAppliedHotkey;
bool gWasOpen = false;
} // namespace

bool initBackends(HWND hwnd, ImGui_ImplDX12_InitInfo& info) {
    std::lock_guard lock(App::get().imguiMutex());
    if (!ImGui::GetCurrentContext()) {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr; // window size is persisted in config.json instead
        io.LogFilename = nullptr;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NoMouseCursorChange;
        // System font (not redistributed); fall back to ImGui's built-in font.
        wchar_t winDir[MAX_PATH] = {};
        GetWindowsDirectoryW(winDir, MAX_PATH);
        const std::filesystem::path font = std::filesystem::path(winDir) / "Fonts" / "segoeui.ttf";
        std::error_code ec;
        if (std::filesystem::exists(font, ec) && io.Fonts->AddFontFromFileTTF(font.string().c_str(), 18.0f)) {
            log::info("ImGui font: {}", font.string());
        } else {
            io.Fonts->AddFontDefault();
            log::info("ImGui font: built-in default");
        }
    }
    gAppliedScale = -1.0f;
    if (!ImGui_ImplWin32_Init(hwnd)) return false;
    if (!ImGui_ImplDX12_Init(&info)) {
        ImGui_ImplWin32_Shutdown();
        return false;
    }
    gBackendsReady = true;
    log::info("ImGui {} backends initialised (Win32 + DX12)", IMGUI_VERSION);
    return true;
}

void shutdownBackends() {
    std::lock_guard lock(App::get().imguiMutex());
    if (!gBackendsReady) return;
    ImGui_ImplDX12_Shutdown();
    ImGui_ImplWin32_Shutdown();
    gBackendsReady = false;
}

bool wantsToDraw() {
    App& app = App::get();
    if (!gBackendsReady) return false;
    if (app.menuOpen()) return true;
    return app.config().hud.enabled;
}

bool buildFrame(float width, float height) {
    App& app = App::get();
    std::lock_guard lock(app.imguiMutex());
    if (!gBackendsReady) return false;

    if (auto p = app.takeLoadedProfile()) hud::HudManager::get().setProfile(std::move(*p));

    ui::UiContext ctx;
    ctx.snapshot = app.snapshot();
    ctx.queue = &app.commands();
    ctx.config = app.config();
    ctx.renderer = app.rendererStatus();
    ctx.buildSummary = app.buildSummary();
    ctx.fps = app.fps();
    ctx.frameTimeMs = app.frameTimeMs();
    ctx.viewportW = width;
    ctx.viewportH = height;
    ctx.profileNames = app.profileNames();
    ctx.profileIoStatus = app.profileIoStatus();
    ctx.saveProfile = [&app](const hud::HudProfile& p) { app.requestProfileSave(p); };
    ctx.loadProfile = [&app](const std::string& n) { app.requestProfileLoad(n); };
    ctx.deleteProfile = [&app](const std::string& n) { app.requestProfileDelete(n); };

    // The menu only exists in a valid Story Mode session.
    const bool sessionOk = ctx.snapshot->session == SessionState::StoryReady || ctx.snapshot->session == SessionState::Suspended;
    if (app.menuOpen() && !sessionOk) {
        app.setMenuOpen(false);
        input::releaseCapture();
    }
    ctx.menuOpen = app.menuOpen();
    ctx.hudEditMode = app.hudEditMode() && ctx.menuOpen;

    if (ctx.config.menu.uiScale != gAppliedScale) {
        ui::applyTheme(ctx.config.menu.uiScale);
        gAppliedScale = ctx.config.menu.uiScale;
    }
    if (ctx.config.menu.toggleKey != gAppliedHotkey) {
        if (auto vk = hotkeyNameToVk(ctx.config.menu.toggleKey)) input::setHotkey(*vk);
        gAppliedHotkey = ctx.config.menu.toggleKey;
    }

    ImGuiIO& io = ImGui::GetIO();
    if (gWasOpen && !ctx.menuOpen) { // menu just closed: drop stale key/mouse state
        io.ClearInputKeys();
        io.ClearInputMouse();
    }
    gWasOpen = ctx.menuOpen;
    io.MouseDrawCursor = ctx.menuOpen;
    ImGui_ImplDX12_NewFrame();
    ImGui_ImplWin32_NewFrame();
    io.DisplaySize = {width, height};
    ImGui::NewFrame();

    if (ctx.config.hud.enabled || ctx.hudEditMode) hud::HudManager::get().draw(ctx, ctx.hudEditMode);
    if (ctx.menuOpen) {
        ui::drawTrainerMenu(ctx);
        hud::HudEditor::get().drawOverlay(ctx);
    }
    ImGui::Render();

    if (ctx.configChanged) app.updateConfig(ctx.config);
    if (ctx.menuOpen != app.menuOpen()) {
        app.setMenuOpen(ctx.menuOpen);
        if (!ctx.menuOpen) input::releaseCapture();
    }
    app.setHudEditMode(ctx.hudEditMode && ctx.menuOpen);

    const ImDrawData* dd = ImGui::GetDrawData();
    return dd && dd->TotalVtxCount > 0;
}

void renderDrawData(ID3D12GraphicsCommandList* list) {
    ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), list);
}

} // namespace trainer::render::ImGuiLayer
