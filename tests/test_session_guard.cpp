#include <doctest/doctest.h>

#include "core/CommandQueue.hpp"
#include "game/SessionGuard.hpp"

using namespace trainer;

namespace {
SessionProbe clean(std::uint32_t t) {
    SessionProbe p;
    p.versionSupported = true;
    p.playerPlaying = true;
    p.playerPedExists = true;
    p.nowMs = t;
    return p;
}
} // namespace

TEST_CASE("guard: starts NotReady and needs a stable clean window") {
    SessionGuard g(1000);
    CHECK(g.state() == SessionState::NotReady);
    g.update(clean(0));
    CHECK(g.state() == SessionState::NotReady);
    g.update(clean(999));
    CHECK_FALSE(g.allowsGameplay());
    g.update(clean(1000));
    CHECK(g.state() == SessionState::StoryReady);
}

TEST_CASE("guard: loading / unknown state blocks") {
    SessionGuard g(0);
    auto p = clean(0);
    p.loadingScreen = true;
    g.update(p);
    CHECK(g.state() == SessionState::NotReady);
    p = clean(1);
    p.playerPedExists = false;
    g.update(p);
    CHECK_FALSE(g.allowsGameplay());
}

TEST_CASE("guard: any multiplayer signal blocks, even if others are negative") {
    for (int which = 0; which < 3; ++which) {
        SessionGuard g(0);
        g.update(clean(0));
        REQUIRE(g.allowsGameplay());
        auto p = clean(10);
        if (which == 0) p.networkSessionActive = true;
        if (which == 1) p.networkGameInProgress = true;
        if (which == 2) p.networkInSession = true;
        g.update(p);
        CHECK(g.state() == SessionState::NotReady);
        CHECK(g.multiplayerDetected());
    }
}

TEST_CASE("guard: unsupported build never becomes ready") {
    SessionGuard g(0);
    auto p = clean(0);
    p.versionSupported = false;
    for (std::uint32_t t = 0; t < 10000; t += 1000) { p.nowMs = t; g.update(p); }
    CHECK(g.state() == SessionState::NotReady);
}

TEST_CASE("guard: suspend on switch, revalidate before resuming") {
    SessionGuard g(500);
    g.update(clean(0));
    g.update(clean(500));
    REQUIRE(g.allowsGameplay());
    auto p = clean(600);
    p.playerSwitching = true;
    g.update(p);
    CHECK(g.state() == SessionState::Suspended);
    g.update(clean(700));
    CHECK(g.state() == SessionState::Suspended); // not yet stable
    g.update(clean(1200));
    CHECK(g.state() == SessionState::StoryReady);
}

TEST_CASE("guard: shutdown is terminal") {
    SessionGuard g(0);
    g.update(clean(0));
    g.shutdown();
    g.update(clean(100));
    CHECK(g.state() == SessionState::Shutdown);
}

TEST_CASE("guard + queue: queued commands are cancelled on suspend") {
    CommandQueue q(8);
    q.setAccepting(true);
    auto id = q.push(Command{.type = CommandType::HealPlayer});
    REQUIRE(id);
    q.setAccepting(false, "suspended");
    CHECK(q.size() == 0);
    CHECK(q.result(*id)->status == CommandStatus::Cancelled);
    CHECK_FALSE(q.push(Command{.type = CommandType::HealPlayer}));
}
