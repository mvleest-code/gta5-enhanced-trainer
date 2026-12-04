#pragma once
#include "core/GameSnapshot.hpp"

#include <cstdint>
#include <string>

namespace trainer {

// Raw observations gathered on the game thread each tick (from natives).
// Pure data so the guard is testable without GTA.
struct SessionProbe {
    bool versionSupported = false;     // build check passed
    bool networkSessionActive = false; // NETWORK_IS_SESSION_ACTIVE
    bool networkGameInProgress = false;// NETWORK_IS_GAME_IN_PROGRESS
    bool networkInSession = false;     // NETWORK_IS_IN_SESSION
    bool loadingScreen = false;        // GET_IS_LOADING_SCREEN_ACTIVE
    bool playerSwitching = false;      // IS_PLAYER_SWITCH_IN_PROGRESS
    bool playerPlaying = false;        // IS_PLAYER_PLAYING(PLAYER_ID())
    bool playerPedExists = false;      // DOES_ENTITY_EXIST(PLAYER_PED_ID())
    bool screenFadedOut = false;       // IS_SCREEN_FADED_OUT
    std::uint32_t nowMs = 0;           // monotonically increasing tick time
};

// NotReady -> StoryReady -> Suspended -> (StoryReady) ... -> Shutdown.
// Only StoryReady allows gameplay commands. Any multiplayer signal forces
// NotReady. Resuming after a loading screen / switch requires the probe to be
// clean for `stableMs` consecutively.
class SessionGuard {
public:
    explicit SessionGuard(std::uint32_t stableMs = 1500) : stableMs_(stableMs) {}

    // Returns true if the state changed this update.
    bool update(const SessionProbe& p);
    void shutdown();

    SessionState state() const { return state_; }
    const std::string& reason() const { return reason_; }
    bool allowsGameplay() const { return state_ == SessionState::StoryReady; }
    bool multiplayerDetected() const { return multiplayer_; }

private:
    bool setState(SessionState s, std::string reason);

    SessionState state_ = SessionState::NotReady;
    std::string reason_ = "waiting for Story Mode";
    std::uint32_t stableMs_;
    std::uint32_t cleanSinceMs_ = 0;
    bool cleanStreak_ = false;
    bool everReady_ = false;
    bool multiplayer_ = false;
};

} // namespace trainer
