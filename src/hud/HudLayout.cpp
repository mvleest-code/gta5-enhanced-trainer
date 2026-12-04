#include "hud/HudLayout.hpp"

#include <algorithm>
#include <cmath>

namespace trainer::hud {

std::string_view anchorName(Anchor a) {
    switch (a) {
    case Anchor::TopLeft: return "top-left";
    case Anchor::TopRight: return "top-right";
    case Anchor::Center: return "center";
    case Anchor::BottomLeft: return "bottom-left";
    case Anchor::BottomRight: return "bottom-right";
    }
    return "top-left";
}

std::optional<Anchor> parseAnchor(std::string_view s) {
    for (Anchor a : {Anchor::TopLeft, Anchor::TopRight, Anchor::Center, Anchor::BottomLeft, Anchor::BottomRight})
        if (anchorName(a) == s) return a;
    return std::nullopt;
}

float viewportScale(Vec2 viewport, float userScale) {
    const float h = viewport.y > 1.0f ? viewport.y : kReferenceHeight;
    return std::clamp(userScale, 0.25f, 4.0f) * (h / kReferenceHeight);
}

Vec2 anchorPoint(Anchor a, Vec2 vp) {
    switch (a) {
    case Anchor::TopLeft: return {0, 0};
    case Anchor::TopRight: return {vp.x, 0};
    case Anchor::Center: return {vp.x * 0.5f, vp.y * 0.5f};
    case Anchor::BottomLeft: return {0, vp.y};
    case Anchor::BottomRight: return {vp.x, vp.y};
    }
    return {0, 0};
}

namespace {
// Fraction of the widget size that sits left/above the anchor point.
Vec2 pivot(Anchor a) {
    switch (a) {
    case Anchor::TopLeft: return {0, 0};
    case Anchor::TopRight: return {1, 0};
    case Anchor::Center: return {0.5f, 0.5f};
    case Anchor::BottomLeft: return {0, 1};
    case Anchor::BottomRight: return {1, 1};
    }
    return {0, 0};
}
} // namespace

Rect layoutWidget(Anchor a, Vec2 off, Vec2 size, Vec2 vp, float scale, float safe) {
    const Vec2 ap = anchorPoint(a, vp);
    const Vec2 pv = pivot(a);
    float x = ap.x + off.x * scale - pv.x * size.x;
    float y = ap.y + off.y * scale - pv.y * size.y;

    const float mx = vp.x * std::clamp(safe, 0.0f, 0.2f);
    const float my = vp.y * std::clamp(safe, 0.0f, 0.2f);
    const float w = std::min(size.x, std::max(0.0f, vp.x - 2 * mx));
    const float h = std::min(size.y, std::max(0.0f, vp.y - 2 * my));
    x = std::clamp(x, mx, std::max(mx, vp.x - mx - w));
    y = std::clamp(y, my, std::max(my, vp.y - my - h));
    return {x, y, w, h};
}

Vec2 offsetFromPosition(Anchor a, Vec2 tl, Vec2 size, Vec2 vp, float scale) {
    const Vec2 ap = anchorPoint(a, vp);
    const Vec2 pv = pivot(a);
    const float s = scale > 0.0001f ? scale : 1.0f;
    return {(tl.x + pv.x * size.x - ap.x) / s, (tl.y + pv.y * size.y - ap.y) / s};
}

float snapToGrid(float v, float grid) {
    if (grid <= 0.0f) return v;
    return std::round(v / grid) * grid;
}

} // namespace trainer::hud
