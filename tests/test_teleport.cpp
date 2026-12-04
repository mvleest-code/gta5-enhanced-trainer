#include <doctest/doctest.h>

#include "core/Catalog.hpp"
#include "core/TeleportMath.hpp"

#include <cmath>
#include <limits>

using namespace trainer;

TEST_CASE("teleport: coordinate validation") {
    CHECK(teleport::isWithinWorld(0, 0, 0));
    CHECK_FALSE(teleport::isWithinWorld(std::nanf(""), 0, 0));
    CHECK_FALSE(teleport::isWithinWorld(std::numeric_limits<float>::infinity(), 0, 0));
    CHECK_FALSE(teleport::isWithinWorld(20000, 0, 0));
    CHECK_FALSE(teleport::isWithinWorld(0, 0, 5000));
}

TEST_CASE("teleport: ground probe finds ground") {
    teleport::GroundProbe g;
    g.start(0, 0, 1000);
    CHECK(g.phase() == teleport::GroundProbe::Phase::Probing);
    g.feed(false, 0, 1010);
    g.feed(true, 42.5f, 1020);
    CHECK(g.phase() == teleport::GroundProbe::Phase::Done);
    CHECK(*g.resultZ() == doctest::Approx(42.5f));
}

TEST_CASE("teleport: ground probe times out (no freeze)") {
    teleport::GroundProbe g;
    g.start(0, 0, 0, 5000);
    std::uint32_t t = 0;
    int ticks = 0;
    while (g.phase() == teleport::GroundProbe::Phase::Probing && ticks < 100000) {
        t += 16;
        g.feed(false, 0, t);
        ++ticks;
    }
    CHECK(g.phase() == teleport::GroundProbe::Phase::Failed);
    CHECK(t >= 5000);
    CHECK(t < 5100);
}

TEST_CASE("teleport: ground probe rejects nonsense heights") {
    teleport::GroundProbe g;
    g.start(0, 0, 0);
    g.feed(true, std::nanf(""), 1);
    CHECK(g.phase() == teleport::GroundProbe::Phase::Probing);
}

TEST_CASE("catalog: entries are sane") {
    for (const auto& l : catalog::locations()) CHECK(teleport::isWithinWorld(l.x, l.y, l.z));
    for (const auto& v : catalog::vehicles()) CHECK(catalog::isValidModelName(v.model));
    CHECK(catalog::isKnownWeatherName("EXTRASUNNY"));
    CHECK_FALSE(catalog::isKnownWeatherName("SUNNY; DROP TABLE"));
    CHECK_FALSE(catalog::isValidModelName("../adder"));
    CHECK_FALSE(catalog::isValidModelName(""));
}
