#pragma once
#include "hud/HudProfile.hpp"
#include "hud/widgets/Widgets.hpp"
#include "ui/UiContext.hpp"

#include <unordered_map>

namespace trainer::hud {

// Draws the active HUD profile onto the foreground draw list. Independent of
// the menu: it renders whenever the HUD is enabled, captures no input and has
// no game or DirectX dependencies.
class HudManager {
public:
    static HudManager& get();

    void setProfile(HudProfile p);
    HudProfile& profile() { return profile_; }
    const HudProfile& profile() const { return profile_; }

    // Returns true if anything was drawn.
    bool draw(const ui::UiContext& ctx, bool editorPreview);

    // Last laid-out rect per widget id (pixels), used by the editor for dragging.
    const std::unordered_map<std::string, Rect>& lastRects() const { return lastRects_; }

    HudTheme theme;

private:
    HudProfile profile_ = defaultProfile();
    std::unordered_map<std::string, Rect> lastRects_;
};

bool hudHiddenByGameState(const HudProfile& p, const GameSnapshot& s);

} // namespace trainer::hud
