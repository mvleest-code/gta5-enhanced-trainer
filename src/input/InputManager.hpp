#pragma once
#include <windows.h>

namespace trainer::input {

// Subclasses the game window procedure (no global hooks). The hotkey
// (default INSERT) is read from exactly this one source and edge-triggered.
bool install(HWND gameWindow);
void uninstall();
// Release mouse/keyboard capture and forget key state (focus loss, suspend, errors).
void releaseCapture();
void setHotkey(int vk);

} // namespace trainer::input
