#pragma once

namespace trainer {

// Edge-triggered toggle for a single hotkey, fed from exactly one source
// (the game window's WM_KEYDOWN/WM_KEYUP). Holding the key never re-toggles,
// even if the "previous state" bit from Windows is lost (focus changes).
class KeyEdgeDetector {
public:
    explicit KeyEdgeDetector(int vk) : vk_(vk) {}

    void setKey(int vk) { vk_ = vk; down_ = false; }
    int key() const { return vk_; }

    // wasDownBefore = bit 30 of WM_KEYDOWN lParam (auto-repeat).
    // Returns true exactly once per physical press.
    bool onKeyDown(int vk, bool wasDownBefore);
    void onKeyUp(int vk);
    // Focus loss / Alt+Tab / suspend: forget key state.
    void reset() { down_ = false; }
    bool isDown() const { return down_; }

private:
    int vk_;
    bool down_ = false;
};

} // namespace trainer
