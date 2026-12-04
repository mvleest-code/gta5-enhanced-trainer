#include "game/SessionGuard.hpp"

namespace trainer {

bool SessionGuard::setState(SessionState s, std::string reason) {
    const bool changed = s != state_;
    state_ = s;
    reason_ = std::move(reason);
    return changed;
}

bool SessionGuard::update(const SessionProbe& p) {
    if (state_ == SessionState::Shutdown) return false;

    // Hard blocks: never trust a single negative network check – any positive one blocks.
    multiplayer_ = p.networkSessionActive || p.networkGameInProgress || p.networkInSession;
    if (!p.versionSupported) {
        cleanStreak_ = false;
        return setState(SessionState::NotReady, "unsupported game build");
    }
    if (multiplayer_) {
        cleanStreak_ = false;
        everReady_ = false;
        return setState(SessionState::NotReady, "network/multiplayer session detected");
    }

    const char* transient = nullptr;
    if (p.loadingScreen) transient = "loading screen";
    else if (p.playerSwitching) transient = "character switch in progress";
    else if (!p.playerPedExists) transient = "no valid player ped";
    else if (!p.playerPlaying) transient = "player not playing (dead/arrested/transition)";
    else if (p.screenFadedOut) transient = "screen faded out";

    if (transient) {
        cleanStreak_ = false;
        return setState(everReady_ ? SessionState::Suspended : SessionState::NotReady, transient);
    }

    if (state_ == SessionState::StoryReady) return false;

    // Require a stable clean window before (re-)entering StoryReady.
    if (!cleanStreak_) {
        cleanStreak_ = true;
        cleanSinceMs_ = p.nowMs;
    }
    if (p.nowMs - cleanSinceMs_ >= stableMs_) {
        everReady_ = true;
        return setState(SessionState::StoryReady, "Story Mode active");
    }
    return setState(state_, "validating session");
}

void SessionGuard::shutdown() { setState(SessionState::Shutdown, "shutdown"); }

} // namespace trainer
