#pragma once
#include "ui/UiContext.hpp"

#include <string>

namespace trainer::hud {

// HUD editor: only reachable from the trainer menu (HUD Editor page). While
// edit mode is on, widgets are drawn with demo data where needed and can be
// dragged; when the menu closes, edit mode ends and the HUD is click-through.
class HudEditor {
public:
    static HudEditor& get();
    void drawPanel(ui::UiContext& ctx);   // inside the menu page
    void drawOverlay(ui::UiContext& ctx); // drag handles on top of the HUD (edit mode only)

private:
    std::string selected_ = "health_armor";
    std::string dragging_;
    float grabX_ = 0, grabY_ = 0;
    char newProfileName_[49] = "";
    bool dirty_ = false;
};

} // namespace trainer::hud
