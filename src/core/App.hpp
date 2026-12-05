#pragma once
// Central application object shared by the script (game) thread, the render
// thread (Present hook) and the window thread (WndProc).
//
// Ownership rules:
//  - Natives: script thread only (App::scriptMain / tick).
//  - ImGui:   render thread, guarded by imguiMutex() against WndProc input.
//  - Disk I/O: script thread only (config, profiles, logs flushing).
#include "core/CommandQueue.hpp"
#include "core/Config.hpp"
#include "core/Diagnostics.hpp"
#include "core/GameSnapshot.hpp"
#include "hud/HudProfile.hpp"

#include <windows.h>

#include <atomic>
#include <filesystem>
#include <functional>
#include <memory>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace trainer {

namespace features { class FeatureManager; }

class App {
public:
    static App& get();

    // DllMain only: store the module handle. No heavy work here.
    void attach(HMODULE module);
    // Process detach. `processTerminating` = lpReserved != nullptr.
    void detach(bool processTerminating);
    // Script Hook V script entry; never returns while the script runs.
    void scriptMain();

    HMODULE module() const { return module_; }
    const std::filesystem::path& dataDir() const { return dataDir_; }

    CommandQueue& commands() { return commands_; }

    std::shared_ptr<const GameSnapshot> snapshot() const { return snapshot_.load(); }

    // Menu visibility (render/window threads write, script thread reads).
    bool menuOpen() const { return menuOpen_.load(); }
    void setMenuOpen(bool open);
    bool hudEditMode() const { return hudEditMode_.load(); }
    void setHudEditMode(bool on) { hudEditMode_ = on; }

    // Config: copy for readers, update marks it dirty (saved by script thread).
    TrainerConfig config() const;
    bool hudOverlayEnabled() const;
    void updateConfig(const TrainerConfig& c);

    // HUD profile exchange between render thread (editor) and script thread (disk).
    void requestProfileSave(const hud::HudProfile& p);
    void requestProfileLoad(const std::string& name);
    void requestProfileDelete(const std::string& name);
    std::optional<hud::HudProfile> takeLoadedProfile();
    std::vector<std::string> profileNames() const;
    std::string profileIoStatus() const;

    struct SettingsProfilesView {
        std::string active = "Standaard";
        std::vector<std::string> names{"Standaard"};
        std::string status;
    };
    SettingsProfilesView settingsProfilesView() const;
    void requestSettingsProfile(const std::string& name, bool save);

    // Renderer diagnostics
    RendererStatus rendererStatus() const;
    void updateRendererStatus(const std::function<void(RendererStatus&)>& fn);

    std::string buildSummary() const;
    std::mutex& imguiMutex() { return imguiMutex_; }
    std::atomic<float>& fps() { return fps_; }
    std::atomic<float>& frameTimeMs() { return frameTimeMs_; }

private:
    App() = default;
    void initOnScriptThread();
    void tick();
    void processIo();
    void loadSettingsProfiles();
    void processSettingsProfile(features::FeatureManager& features);
    void refreshProfileList();
    std::filesystem::path profilePath(const std::string& name) const;

    HMODULE module_ = nullptr;
    std::filesystem::path dataDir_;
    CommandQueue commands_{64, 32};
    std::atomic<std::shared_ptr<const GameSnapshot>> snapshot_{std::make_shared<GameSnapshot>()};
    std::atomic<bool> menuOpen_{false};
    std::atomic<bool> hudEditMode_{false};
    std::atomic<float> fps_{0.0f};
    std::atomic<float> frameTimeMs_{0.0f};

    mutable std::mutex configMutex_;
    TrainerConfig config_;
    bool configDirty_ = false;
    std::uint32_t configDirtySinceMs_ = 0;

    mutable std::mutex ioMutex_;
    std::optional<hud::HudProfile> pendingSave_;
    std::optional<std::string> pendingLoad_;
    std::optional<std::string> pendingDelete_;
    std::optional<hud::HudProfile> loadedProfile_;
    std::vector<std::string> profileNames_;
    std::string profileIoStatus_;

    struct SettingsProfile {
        TrainerConfig config;
        std::array<bool, kToggleCount> toggles{};
        float runSpeed = 1.0f;
        float timeScale = 0.5f;
        int rapidFireIntervalMs = kDefaultRapidFireIntervalMs;
    };
    struct SettingsProfileRequest {
        std::string name;
        bool save;
    };
    std::map<std::string, SettingsProfile> settingsProfiles_; // script thread
    std::string activeSettingsProfile_ = "Standaard";         // script thread
    SettingsProfilesView settingsProfilesView_;             // ioMutex_
    std::optional<SettingsProfileRequest> pendingSettingsProfile_; // ioMutex_

    mutable std::mutex rendererMutex_;
    RendererStatus renderer_;

    std::string buildSummary_ = "unknown";
    std::mutex imguiMutex_;
    bool initialized_ = false;
};

} // namespace trainer
