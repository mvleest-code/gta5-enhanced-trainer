#pragma once
// HUD widget contract and registry. Widgets only get read-only snapshot data;
// they never call natives. New widgets register themselves in Widgets.cpp's
// registry table without touching HudManager.
#include "core/GameSnapshot.hpp"
#include "hud/HudProfile.hpp"

#include <imgui.h>

#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace trainer::hud {

struct HudTheme {
    ImU32 background = IM_COL32(12, 14, 18, 170);
    ImU32 text = IM_COL32(235, 238, 242, 255);
    ImU32 muted = IM_COL32(150, 156, 166, 255);
    ImU32 health = IM_COL32(88, 200, 120, 255);
    ImU32 armour = IM_COL32(90, 160, 240, 255);
    ImU32 warning = IM_COL32(240, 180, 60, 255);
    ImU32 danger = IM_COL32(230, 80, 80, 255);
    float rounding = 6.0f;
};

struct WidgetDrawArgs {
    ImDrawList* dl = nullptr;
    ImVec2 pos;            // top-left in pixels (already laid out)
    float scale = 1.0f;    // viewport scale * widget scale
    float opacity = 1.0f;
    const WidgetConfig* config = nullptr;
    const HudTheme* theme = nullptr;
    bool demo = false;     // editor preview with demo data (clearly labelled)
    float fps = 0;         // measured on the render thread
    float frameTimeMs = 0;
};

class IHudWidget {
public:
    virtual ~IHudWidget() = default;
    virtual std::string_view id() const = 0;
    virtual std::string_view displayName() const = 0;
    virtual WidgetConfig defaults() const = 0;
    // Size in pixels for the current data and scale (used for layout/clamping).
    virtual ImVec2 measure(const GameSnapshot& s, float scale, const WidgetConfig& c) const = 0;
    // Whether there is real data to show (missing data -> widget hidden).
    virtual bool hasData(const GameSnapshot& s, const WidgetConfig& c) const = 0;
    virtual void render(const GameSnapshot& s, const WidgetDrawArgs& a) const = 0;
};

const std::vector<std::unique_ptr<IHudWidget>>& widgetRegistry();
const IHudWidget* findWidget(std::string_view id);
const std::set<std::string, std::less<>>& knownWidgetIds();

// Built-in default profile (identical to config/hud.default.json).
HudProfile defaultProfile();
// Snapshot with labelled demo values for the editor preview.
GameSnapshot demoSnapshot();

// Health in GTA: 100 = dead threshold for peds; display 0..1 above it.
float healthFraction(int health, int maxHealth);

} // namespace trainer::hud
