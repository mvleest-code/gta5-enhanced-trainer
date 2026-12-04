#pragma once
#include "hud/HudLayout.hpp"

#include <cstdint>
#include <filesystem>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace trainer::hud {

inline constexpr int kProfileSchemaVersion = 1;
inline constexpr std::size_t kMaxWidgets = 64;
inline constexpr std::uintmax_t kMaxProfileBytes = 256 * 1024;

enum class Visibility { Always, InVehicle, OnFoot };
std::string_view visibilityName(Visibility v);

struct WidgetConfig {
    std::string id;
    bool enabled = true;
    Anchor anchor = Anchor::TopLeft;
    Vec2 offset{24, 24};
    float scale = 1.0f;
    float opacity = 1.0f;
    int zIndex = 0;
    Visibility visibility = Visibility::Always;
    std::string unit = "km/h";       // speedometer only
    std::uint32_t color = 0xFFFFFFFF; // RGBA, accent colour
    float fontSize = 18.0f;
};

struct HudProfile {
    int schemaVersion = kProfileSchemaVersion;
    std::string name = "Default";
    bool hideDuringCutscenes = true;
    bool hideDuringPause = true;
    bool hideDuringLoading = true;
    bool replaceVanillaHud = false;   // reserved; not implemented in MVP
    float gridSize = 8.0f;
    std::vector<WidgetConfig> widgets;

    WidgetConfig* find(std::string_view id);
    const WidgetConfig* find(std::string_view id) const;
};

struct ProfileParseResult {
    HudProfile profile;
    bool parsedOk = false;
    std::vector<std::string> warnings;
};

// `knownWidgetIds`: unknown ids are skipped and reported, never fatal.
ProfileParseResult parseProfile(std::string_view jsonText, const std::set<std::string, std::less<>>& knownWidgetIds);
std::string serializeProfile(const HudProfile& p);

bool isSafeProfileName(std::string_view name);

} // namespace trainer::hud
