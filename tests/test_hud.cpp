#include <doctest/doctest.h>

#include "core/Config.hpp"
#include "hud/HudLayout.hpp"
#include "hud/HudProfile.hpp"

using namespace trainer::hud;

namespace {
const std::set<std::string, std::less<>> kKnown = {"health_armor", "cash", "speedometer", "wanted"};

bool inside(const Rect& r, Vec2 vp) {
    return r.x >= 0 && r.y >= 0 && r.x + r.w <= vp.x + 0.01f && r.y + r.h <= vp.y + 0.01f;
}
} // namespace

TEST_CASE("hud: anchors place widget pivot correctly") {
    const Vec2 vp{1920, 1080};
    auto r = layoutWidget(Anchor::BottomRight, {-32, -32}, {200, 100}, vp, 1.0f, 0.0f);
    CHECK(r.x == doctest::Approx(1920 - 32 - 200));
    CHECK(r.y == doctest::Approx(1080 - 32 - 100));
    r = layoutWidget(Anchor::TopLeft, {24, 24}, {100, 50}, vp, 1.0f, 0.0f);
    CHECK(r.x == doctest::Approx(24));
    r = layoutWidget(Anchor::Center, {0, 0}, {100, 50}, vp, 1.0f, 0.0f);
    CHECK(r.x == doctest::Approx(910));
    CHECK(r.y == doctest::Approx(515));
}

TEST_CASE("hud: offsets scale with viewport height (1080p/1440p/4K/ultrawide)") {
    for (Vec2 vp : {Vec2{1920, 1080}, Vec2{2560, 1440}, Vec2{3840, 2160}, Vec2{3440, 1440}, Vec2{1280, 720}}) {
        const float s = viewportScale(vp, 1.0f);
        CHECK(s == doctest::Approx(vp.y / 1080.0f));
        auto r = layoutWidget(Anchor::TopRight, {-24, 24}, {220 * s, 60 * s}, vp, s, 0.0f);
        CHECK(inside(r, vp));
        CHECK(r.x + r.w == doctest::Approx(vp.x - 24 * s).epsilon(0.01));
        // with the default 2% safe area the widget is pushed inward, still on screen
        auto safe = layoutWidget(Anchor::TopRight, {-24, 24}, {220 * s, 60 * s}, vp, s);
        CHECK(inside(safe, vp));
        CHECK(safe.x + safe.w <= vp.x * 0.98f + 0.01f);
    }
}

TEST_CASE("hud: clamping keeps widget on screen") {
    const Vec2 vp{1280, 720};
    auto r = layoutWidget(Anchor::TopLeft, {5000, 5000}, {300, 100}, vp, 1.0f);
    CHECK(inside(r, vp));
    r = layoutWidget(Anchor::BottomRight, {500, 500}, {300, 100}, vp, 1.0f);
    CHECK(inside(r, vp));
    r = layoutWidget(Anchor::TopLeft, {0, 0}, {5000, 5000}, vp, 1.0f); // larger than screen
    CHECK(inside(r, vp));
}

TEST_CASE("hud: offsetFromPosition inverts layout") {
    const Vec2 vp{2560, 1440};
    const float s = viewportScale(vp, 1.0f);
    // offsets pointing into the screen for each anchor (no clamping involved)
    const std::pair<Anchor, Vec2> cases[] = {
        {Anchor::TopLeft, {40, 60}}, {Anchor::TopRight, {-40, 60}}, {Anchor::Center, {40, -60}},
        {Anchor::BottomLeft, {40, -60}}, {Anchor::BottomRight, {-40, -60}}};
    for (auto [a, o] : cases) {
        auto r = layoutWidget(a, o, {200, 80}, vp, s, 0.0f);
        auto off = offsetFromPosition(a, {r.x, r.y}, {200, 80}, vp, s);
        CHECK(off.x == doctest::Approx(o.x));
        CHECK(off.y == doctest::Approx(o.y));
    }
}

TEST_CASE("hud: grid snapping") {
    CHECK(snapToGrid(13, 8) == doctest::Approx(16));
    CHECK(snapToGrid(-13, 8) == doctest::Approx(-16));
    CHECK(snapToGrid(13, 0) == doctest::Approx(13));
}

TEST_CASE("hud: profile round-trip") {
    HudProfile p;
    p.name = "Test";
    WidgetConfig w;
    w.id = "speedometer";
    w.anchor = Anchor::BottomRight;
    w.offset = {-32, -32};
    w.scale = 1.2f;
    w.visibility = Visibility::InVehicle;
    w.unit = "mph";
    w.color = 0x11223344;
    p.widgets.push_back(w);
    auto r = parseProfile(serializeProfile(p), kKnown);
    REQUIRE(r.parsedOk);
    CHECK(r.warnings.empty());
    REQUIRE(r.profile.widgets.size() == 1);
    const auto& o = r.profile.widgets[0];
    CHECK(o.anchor == Anchor::BottomRight);
    CHECK(o.offset.x == doctest::Approx(-32));
    CHECK(o.scale == doctest::Approx(1.2f));
    CHECK(o.visibility == Visibility::InVehicle);
    CHECK(o.unit == "mph");
    CHECK(o.color == 0x11223344u);
    CHECK(r.profile.name == "Test");
}

TEST_CASE("hud: unknown widgets / bad values are skipped, not fatal") {
    auto r = parseProfile(R"({"schemaVersion":1,"name":"X","widgets":[
        {"id":"health_armor","anchor":"nowhere","scale":999,"opacity":-3},
        {"id":"laser_cannon"},
        {"noid":true},
        {"id":"health_armor"}
    ]})", kKnown);
    REQUIRE(r.parsedOk);
    REQUIRE(r.profile.widgets.size() == 1);
    CHECK(r.profile.widgets[0].anchor == Anchor::TopLeft);
    CHECK(r.profile.widgets[0].scale == doctest::Approx(4.0f));
    CHECK(r.profile.widgets[0].opacity == doctest::Approx(0.0f));
    CHECK(r.warnings.size() == 4);
}

TEST_CASE("hud: corrupt / oversized profile") {
    CHECK_FALSE(parseProfile("nope", kKnown).parsedOk);
    std::string big(300 * 1024, ' ');
    CHECK_FALSE(parseProfile(big, kKnown).parsedOk);
}

TEST_CASE("hud: example profile from the spec parses") {
    auto r = parseProfile(R"({
      "schemaVersion": 1, "name": "Default", "enabled": false,
      "hideDuringCutscenes": true, "hideDuringPause": true, "hideDuringLoading": true, "replaceVanillaHud": false,
      "widgets": [
        {"id":"health_armor","enabled":true,"anchor":"bottom-left","offset":[24,-30],"scale":1.0,"opacity":0.9,"zIndex":10},
        {"id":"cash","enabled":true,"anchor":"top-right","offset":[-24,24],"scale":1.0,"opacity":1.0,"zIndex":20},
        {"id":"speedometer","enabled":true,"anchor":"bottom-right","offset":[-32,-32],"scale":1.2,"opacity":0.95,"zIndex":30,"visibility":"in_vehicle","unit":"km/h"}
      ]})", kKnown);
    CHECK(r.parsedOk);
    CHECK(r.profile.widgets.size() == 3);
    CHECK(r.warnings.empty());
}

TEST_CASE("hud: shipped config/hud.default.json and defaults.json are valid") {
    const std::set<std::string, std::less<>> all = {"health_armor", "cash", "wanted", "speedometer", "vehicle_info",
                                                    "weapon_ammo", "clock", "location", "performance", "trainer_status"};
    auto text = trainer::readTextFile(std::string(TRAINER_SOURCE_DIR) + "/config/hud.default.json");
    REQUIRE(text);
    auto r = parseProfile(*text, all);
    CHECK(r.parsedOk);
    CHECK(r.warnings.empty());
    CHECK(r.profile.widgets.size() == all.size());
    auto cfgText = trainer::readTextFile(std::string(TRAINER_SOURCE_DIR) + "/config/defaults.json");
    REQUIRE(cfgText);
    auto c = trainer::parseConfig(*cfgText);
    CHECK(c.parsedOk);
    CHECK(c.warnings.empty());
}

TEST_CASE("hud: safe profile names") {
    CHECK(isSafeProfileName("Default"));
    CHECK(isSafeProfileName("My HUD-2"));
    CHECK_FALSE(isSafeProfileName("../x"));
    CHECK_FALSE(isSafeProfileName("C:\\x"));
    CHECK_FALSE(isSafeProfileName(""));
}
