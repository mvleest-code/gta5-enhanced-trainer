#include "hud/HudManager.hpp"

#include <algorithm>
#include <vector>

namespace trainer::hud {

HudManager& HudManager::get() {
    static HudManager m;
    return m;
}

void HudManager::setProfile(HudProfile p) {
    // Ensure every registered widget has a config entry (new widgets after an update).
    for (const auto& w : widgetRegistry())
        if (!p.find(w->id())) {
            WidgetConfig c = w->defaults();
            c.enabled = false;
            p.widgets.push_back(c);
        }
    profile_ = std::move(p);
    lastRects_.clear();
}

bool hudHiddenByGameState(const HudProfile& p, const GameSnapshot& s) {
    if (s.session != SessionState::StoryReady) return true;
    if (p.hideDuringCutscenes && s.cutscene) return true;
    if (p.hideDuringPause && s.pauseMenu) return true;
    if (p.hideDuringLoading && s.loading) return true;
    return false;
}

bool HudManager::draw(const ui::UiContext& ctx, bool preview) {
    static const GameSnapshot demo = demoSnapshot();
    const GameSnapshot& real = *ctx.snapshot;
    if (!preview && hudHiddenByGameState(profile_, real)) return false;

    std::vector<const WidgetConfig*> order;
    for (const auto& c : profile_.widgets)
        if (c.enabled) order.push_back(&c);
    std::stable_sort(order.begin(), order.end(), [](auto* a, auto* b) { return a->zIndex < b->zIndex; });

    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const Vec2 vp{ctx.viewportW, ctx.viewportH};
    bool drew = false;
    lastRects_.clear();
    for (const WidgetConfig* c : order) {
        const IHudWidget* w = findWidget(c->id);
        if (!w) continue;
        bool useDemo = false;
        const GameSnapshot* data = &real;
        if (!w->hasData(real, *c)) {
            if (!preview) continue; // no fake values in the live HUD
            data = &demo;
            useDemo = true;
        }
        if (!preview) {
            if (c->visibility == Visibility::InVehicle && !real.inVehicle) continue;
            if (c->visibility == Visibility::OnFoot && real.inVehicle) continue;
        }
        const float scale = viewportScale(vp, ctx.config.menu.uiScale) * c->scale;
        const ImVec2 size = w->measure(*data, scale, *c);
        const Rect r = layoutWidget(c->anchor, c->offset, {size.x, size.y}, vp, viewportScale(vp, ctx.config.menu.uiScale));
        lastRects_[c->id] = r;
        WidgetDrawArgs args;
        args.dl = dl;
        args.pos = {r.x, r.y};
        args.scale = scale;
        args.opacity = c->opacity;
        args.config = c;
        args.theme = &theme;
        args.demo = useDemo;
        args.fps = ctx.fps;
        args.frameTimeMs = ctx.frameTimeMs;
        w->render(*data, args);
        drew = true;
    }
    return drew;
}

} // namespace trainer::hud
