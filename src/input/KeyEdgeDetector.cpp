#include "input/KeyEdgeDetector.hpp"

namespace trainer {

bool KeyEdgeDetector::onKeyDown(int vk, bool wasDownBefore) {
    if (vk != vk_) return false;
    if (down_ || wasDownBefore) {
        // Auto-repeat, or a press that began before focus returned: no toggle.
        down_ = true;
        return false;
    }
    down_ = true;
    return true;
}

void KeyEdgeDetector::onKeyUp(int vk) {
    if (vk == vk_) down_ = false;
}

} // namespace trainer
