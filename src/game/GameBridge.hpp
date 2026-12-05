#pragma once
// Game-thread helpers that read game state through natives.
#include "core/GameSnapshot.hpp"
#include "features/FeatureManager.hpp"
#include "game/SessionGuard.hpp"

namespace trainer::bridge {

SessionProbe probeSession(bool versionSupported);

// Builds the tick context for features; returns false if the player is not valid.
bool buildTickContext(features::TickContext& ctx);

// Fast values (health, speed, position, vehicle, weapon) and, when
// `includeSlow`, slow values (cash, street/zone, clock).
void fillSnapshot(GameSnapshot& s, const features::TickContext& ctx, bool includeSlow);
void readVehicleTopSpeeds(std::vector<float>& speeds);

// Display gating flags (cutscene, pause menu, loading, mission).
void fillDisplayFlags(GameSnapshot& s);

bool isHoldingWeapon(const features::TickContext& ctx);

// Blocks game controls while the trainer menu owns input (per frame).
void disableGameControls();

} // namespace trainer::bridge
