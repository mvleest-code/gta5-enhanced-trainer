#include "input/InputManager.hpp"

#include "core/App.hpp"
#include "core/Logger.hpp"
#include "input/KeyEdgeDetector.hpp"

#include <imgui.h>
#include <imgui_impl_win32.h>

#include <atomic>
#include <mutex>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace trainer::input {
namespace {

std::mutex gMutex;
HWND gHwnd = nullptr;
WNDPROC gOriginal = nullptr;
KeyEdgeDetector gHotkey{VK_INSERT};
std::atomic<bool> gReleasePending{false};

bool sessionAllowsMenu() {
    const auto s = App::get().snapshot();
    return s && s->session == SessionState::StoryReady;
}

bool isKeyboardMessage(UINT m) {
    return m == WM_KEYDOWN || m == WM_KEYUP || m == WM_SYSKEYDOWN || m == WM_SYSKEYUP || m == WM_CHAR || m == WM_SYSCHAR ||
           m == WM_UNICHAR || m == WM_DEADCHAR;
}
bool isMouseMessage(UINT m) {
    return (m >= WM_MOUSEFIRST && m <= WM_MOUSELAST) || m == WM_INPUT || m == WM_MOUSEHOVER || m == WM_MOUSELEAVE ||
           m == WM_NCMOUSEMOVE;
}

void closeMenu(const char* why) {
    App& app = App::get();
    if (app.menuOpen()) {
        app.setMenuOpen(false);
        log::debug("menu closed ({})", why);
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    App& app = App::get();

    switch (msg) {
    case WM_KILLFOCUS:
    case WM_ACTIVATEAPP:
        if (msg == WM_KILLFOCUS || wp == FALSE) {
            gHotkey.reset();
            closeMenu("focus lost");
            gReleasePending = true;
        }
        break;
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE) {
            gHotkey.reset();
            closeMenu("deactivated");
            gReleasePending = true;
        }
        break;
    default:
        break;
    }

    // Hotkey: one source of truth, edge-triggered, always consumed.
    if ((msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) && static_cast<int>(wp) == gHotkey.key()) {
        const bool wasDown = (lp & (1 << 30)) != 0;
        if (gHotkey.onKeyDown(static_cast<int>(wp), wasDown)) {
            const bool rendererOk = app.rendererStatus().active;
            if (app.menuOpen()) {
                closeMenu("hotkey");
            } else if (sessionAllowsMenu() && rendererOk) {
                app.setMenuOpen(true);
                log::debug("menu opened (hotkey)");
            } else {
                log::writeLimited(log::Level::Info, "menu-blocked", "menu hotkey ignored: session or renderer not ready");
            }
        }
        return 0;
    }
    if ((msg == WM_KEYUP || msg == WM_SYSKEYUP) && static_cast<int>(wp) == gHotkey.key()) {
        gHotkey.onKeyUp(static_cast<int>(wp));
        return 0;
    }

    if (app.menuOpen()) {
        {
            std::lock_guard lock(app.imguiMutex());
            if (ImGui::GetCurrentContext()) {
                // ESC: close an open popup first, otherwise close the menu.
                if (msg == WM_KEYDOWN && wp == VK_ESCAPE && !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId)) {
                    closeMenu("escape");
                    return 0;
                }
                ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp);
            }
        }
        // The trainer owns input while the menu is open: the game sees nothing.
        // (Game controls are additionally disabled via PAD natives on the script thread.)
        if (msg == WM_INPUT) return DefWindowProcW(hwnd, msg, wp, lp); // required raw-input cleanup
        if (isKeyboardMessage(msg) || isMouseMessage(msg)) return 0;
        if (msg == WM_SETCURSOR) return TRUE; // ImGui draws its own cursor
    }
    return CallWindowProcW(gOriginal, hwnd, msg, wp, lp);
}

} // namespace

bool install(HWND hwnd) {
    std::lock_guard lock(gMutex);
    if (gOriginal) return true;
    if (!hwnd || !IsWindow(hwnd)) return false;
    SetLastError(0);
    const LONG_PTR prev = SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&WndProc));
    if (!prev && GetLastError()) {
        log::error("SetWindowLongPtrW failed: {}", GetLastError());
        return false;
    }
    gOriginal = reinterpret_cast<WNDPROC>(prev);
    gHwnd = hwnd;
    gHotkey.reset();
    log::info("input installed on game window {:p}", static_cast<void*>(hwnd));
    return true;
}

void uninstall() {
    std::lock_guard lock(gMutex);
    if (!gOriginal) return;
    App::get().setMenuOpen(false);
    // Only restore if nobody subclassed after us; otherwise leave our proc in
    // place as a pass-through (it forwards everything when the menu is closed).
    if (IsWindow(gHwnd) && reinterpret_cast<WNDPROC>(GetWindowLongPtrW(gHwnd, GWLP_WNDPROC)) == &WndProc) {
        SetWindowLongPtrW(gHwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(gOriginal));
        gOriginal = nullptr;
        gHwnd = nullptr;
    }
    gHotkey.reset();
}

void releaseCapture() {
    // Thread-agnostic: only flags. ImGui's input state is cleared by the render
    // layer under the ImGui mutex on the first frame after the menu closed.
    gHotkey.reset();
    App::get().setMenuOpen(false);
    gReleasePending = false;
}

void setHotkey(int vk) {
    gHotkey.setKey(vk);
    log::info("menu hotkey set to VK 0x{:02X}", vk);
}

} // namespace trainer::input
