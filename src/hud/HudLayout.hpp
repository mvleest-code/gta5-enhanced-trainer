#pragma once
#include <optional>
#include <string_view>

namespace trainer::hud {

enum class Anchor { TopLeft, TopRight, Center, BottomLeft, BottomRight };

std::string_view anchorName(Anchor a);
std::optional<Anchor> parseAnchor(std::string_view s);

struct Vec2 { float x = 0, y = 0; };
struct Rect { float x = 0, y = 0, w = 0, h = 0; };

// Logical units are defined against a 1080-pixel-high reference so that offsets
// keep their meaning on 1440p/4K and ultrawide (width is not used for scaling).
inline constexpr float kReferenceHeight = 1080.0f;
float viewportScale(Vec2 viewport, float userScale);

// Anchor point on screen (pixels) for a viewport.
Vec2 anchorPoint(Anchor a, Vec2 viewport);

// Widget rect in pixels: anchor + offset (logical units * scale), widget pivot
// matching the anchor (e.g. bottom-right anchor -> widget's bottom-right corner),
// then clamped to the safe area. `sizePx` is the already-scaled widget size.
Rect layoutWidget(Anchor a, Vec2 offsetLogical, Vec2 sizePx, Vec2 viewport, float scale, float safeMarginFraction = 0.02f);

// Inverse: logical offset that places a widget's top-left at `topLeftPx`.
Vec2 offsetFromPosition(Anchor a, Vec2 topLeftPx, Vec2 sizePx, Vec2 viewport, float scale);

float snapToGrid(float v, float grid);

} // namespace trainer::hud
