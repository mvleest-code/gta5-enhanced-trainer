#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace trainer {

inline constexpr int kConfigSchemaVersion = 1;

struct MenuConfig {
    std::string toggleKey = "INSERT";
    int width = 900;
    int height = 600;
    float uiScale = 1.0f;
};

struct HudConfig {
    // Global HUD switch. The profile only describes layout; the effective HUD
    // visibility is exactly this flag (single source of truth).
    bool enabled = false;
    bool crosshair = true;
    std::string profile = "Default";
};

struct GameplayConfig {
    bool restoreOnDisable = true;
    bool suspendDuringMissions = false;
};

struct LoggingConfig {
    std::string level = "info";
    int maxFileSizeMB = 5;
    int maxFiles = 3;
};

struct TrainerConfig {
    int schemaVersion = kConfigSchemaVersion;
    MenuConfig menu;
    HudConfig hud;
    GameplayConfig gameplay;
    LoggingConfig logging;
};

struct ConfigParseResult {
    TrainerConfig config;          // always usable (defaults where invalid)
    bool parsedOk = false;         // false = JSON was corrupt/unreadable, defaults used
    std::vector<std::string> warnings;
};

// Virtual-key code for a configurable hotkey name ("INSERT", "F8", ...). nullopt if not allowed.
std::optional<int> hotkeyNameToVk(std::string_view name);
std::vector<std::string> allowedHotkeyNames();

ConfigParseResult parseConfig(std::string_view jsonText);
std::string serializeConfig(const TrainerConfig& config);

// Loads config.json. Missing file -> defaults (and file is written). Corrupt file ->
// original preserved as config.json.corrupt-<timestamp>, defaults used.
ConfigParseResult loadConfigFile(const std::filesystem::path& path);
bool saveConfigFile(const std::filesystem::path& path, const TrainerConfig& config, std::string* error = nullptr);

// Writes via a temporary file in the same directory and an atomic replace.
bool writeFileAtomic(const std::filesystem::path& path, std::string_view content, std::string* error = nullptr);
std::optional<std::string> readTextFile(const std::filesystem::path& path, std::uintmax_t maxBytes = 1024 * 1024);

} // namespace trainer
