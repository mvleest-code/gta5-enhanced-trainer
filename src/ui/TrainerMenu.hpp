#pragma once
#include "ui/UiContext.hpp"

namespace trainer::ui {

// The main trainer window (navigation left, page right). Render thread only.
void drawTrainerMenu(UiContext& ctx);

} // namespace trainer::ui
