#pragma once
// Everything the ImGui UI (menu, HUD, editor) may see or do. Built per frame by
// the render layer. The UI never calls natives and never touches the disk:
// gameplay goes through `queue`, persistence through the request callbacks.
#include "core/CommandQueue.hpp"
#include "core/Config.hpp"
#include "core/Diagnostics.hpp"
#include "core/GameSnapshot.hpp"
#include "hud/HudProfile.hpp"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace trainer::ui {

struct UiContext {
    std::shared_ptr<const GameSnapshot> snapshot;
    CommandQueue* queue = nullptr;

    TrainerConfig config;          // working copy; set configChanged to persist
    bool configChanged = false;

    bool menuOpen = false;         // in/out
    bool hudEditMode = false;      // in/out

    RendererStatus renderer;
    std::string buildSummary;
    float fps = 0, frameTimeMs = 0;
    float viewportW = 1920, viewportH = 1080;

    std::vector<std::string> profileNames;
    std::string profileIoStatus;
    std::function<void(const hud::HudProfile&)> saveProfile;
    std::function<void(const std::string&)> loadProfile;
    std::function<void(const std::string&)> deleteProfile;

    std::string activeSettingsProfile;
    std::vector<std::string> settingsProfileNames;
    std::string settingsProfileStatus;
    std::optional<std::pair<std::string, bool>> settingsProfileAction; // name, save
};

} // namespace trainer::ui
