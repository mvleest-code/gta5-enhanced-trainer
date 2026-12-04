#include <doctest/doctest.h>

#include "input/KeyEdgeDetector.hpp"

using trainer::KeyEdgeDetector;
constexpr int VK_INS = 0x2D;

TEST_CASE("edge: one toggle per press") {
    KeyEdgeDetector d(VK_INS);
    int toggles = 0;
    for (int i = 0; i < 30; ++i) {
        toggles += d.onKeyDown(VK_INS, false);
        d.onKeyUp(VK_INS);
    }
    CHECK(toggles == 30);
}

TEST_CASE("edge: holding (auto-repeat) toggles once") {
    KeyEdgeDetector d(VK_INS);
    CHECK(d.onKeyDown(VK_INS, false));
    for (int i = 0; i < 50; ++i) CHECK_FALSE(d.onKeyDown(VK_INS, true));
    // even if Windows' repeat bit were missing, our own state prevents re-toggle
    CHECK_FALSE(d.onKeyDown(VK_INS, false));
    d.onKeyUp(VK_INS);
    CHECK(d.onKeyDown(VK_INS, false));
}

TEST_CASE("edge: other keys ignored") {
    KeyEdgeDetector d(VK_INS);
    CHECK_FALSE(d.onKeyDown(0x41, false));
    CHECK(d.onKeyDown(VK_INS, false));
}

TEST_CASE("edge: focus reset; press that started before focus does not toggle") {
    KeyEdgeDetector d(VK_INS);
    CHECK(d.onKeyDown(VK_INS, false));
    d.reset(); // focus lost while held, key-up never arrives
    CHECK_FALSE(d.isDown());
    CHECK_FALSE(d.onKeyDown(VK_INS, true)); // repeat after focus regained
    d.onKeyUp(VK_INS);
    CHECK(d.onKeyDown(VK_INS, false));
}

TEST_CASE("edge: rebinding hotkey") {
    KeyEdgeDetector d(VK_INS);
    d.setKey(0x77);
    CHECK_FALSE(d.onKeyDown(VK_INS, false));
    CHECK(d.onKeyDown(0x77, false));
}
