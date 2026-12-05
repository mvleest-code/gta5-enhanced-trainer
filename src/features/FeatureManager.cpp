#include "features/FeatureManager.hpp"

#include "core/Logger.hpp"
#include "game/Natives.generated.hpp"

#include <algorithm>

namespace trainer::features {

using namespace native;

void FeatureManager::tick(const TickContext& ctx, CommandQueue& queue, bool menuOpen) {
    tickPlayer(ctx);
    tickWeapons(ctx);
    tickRapidFire(ctx, menuOpen);
    tickVehicle(ctx, queue);
    tickWorld(ctx);
    tickTeleport(ctx, queue);
}

void FeatureManager::setToggle(Toggle t, bool on, const TickContext* ctx) {
    const int i = static_cast<int>(t);
    if (toggles_[i] == on) return;
    toggles_[i] = on;
    log::info("feature {} -> {}", toggleName(t), on ? "ON" : "OFF");
    if (on) return;
    // Immediate revert of what this specific toggle changed.
    switch (t) {
    case Toggle::GodMode:
        if (godPed_ && ENTITY::DOES_ENTITY_EXIST(godPed_)) ENTITY::SET_ENTITY_INVINCIBLE(godPed_, FALSE, FALSE);
        godPed_ = 0;
        break;
    case Toggle::Invisible:
        if (invisiblePed_ && ENTITY::DOES_ENTITY_EXIST(invisiblePed_)) ENTITY::SET_ENTITY_VISIBLE(invisiblePed_, TRUE, FALSE);
        invisiblePed_ = 0;
        break;
    case Toggle::FastRun:
        if (runSpeedApplied_) PLAYER::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(runSpeedPlayer_, 1.0f);
        runSpeedApplied_ = false;
        break;
    case Toggle::InfiniteAmmo:
    case Toggle::NoReload:
        revertWeapons();
        break;
    case Toggle::AutoParachute:
        lastParachuteCheckMs_.reset();
        break;
    case Toggle::RapidFire:
        lastRapidShotMs_.reset();
        break;
    case Toggle::VehicleGodMode:
        revertVehicle();
        break;
    case Toggle::FreezeClock:
    case Toggle::SlowMotion:
        revertWorld();
        break;
    default:
        break; // per-frame effects (stamina, super jump, never wanted) simply stop
    }
    (void)ctx;
}

void FeatureManager::execute(const Command& cmd, const TickContext& ctx, CommandQueue& queue) {
    std::string msg;
    bool handled = false, deferred = false, ok = false;

    switch (cmd.type) {
    case CommandType::SetToggle:
        setToggle(cmd.toggle, cmd.flag, &ctx);
        ok = handled = true;
        msg = std::string(toggleName(cmd.toggle)) + (cmd.flag ? " aan" : " uit");
        break;
    case CommandType::SetRunSpeed:
        runSpeed_ = std::clamp(cmd.f[0], 1.0f, 1.49f);
        runSpeedApplied_ = false; // re-apply on next tick
        ok = handled = true;
        msg = "Run speed ingesteld";
        break;
    case CommandType::SetRapidFireInterval:
        rapidFireIntervalMs_ = std::clamp(cmd.i[0], kMinRapidFireIntervalMs, kMaxRapidFireIntervalMs);
        ok = handled = true;
        msg = "Snelvuurinterval ingesteld";
        break;
    case CommandType::SetTimeScale:
        timeScale_ = std::clamp(cmd.f[0], 0.1f, 1.0f);
        ok = handled = true;
        msg = "Slow-motion schaal ingesteld";
        break;
    case CommandType::RestoreDefaults:
        restoreDefaults(&ctx);
        ok = handled = true;
        msg = "Tijdelijke effecten hersteld";
        break;
    default:
        break;
    }
    if (!handled) ok = execPlayer(cmd, ctx, msg, handled);
    if (!handled) ok = execMoney(cmd, ctx, msg, handled);
    if (!handled) ok = execWeapons(cmd, ctx, msg, handled);
    if (!handled) ok = execVehicle(cmd, ctx, queue, msg, handled, deferred);
    if (!handled) ok = execWorld(cmd, msg, handled);
    if (!handled) ok = execTeleport(cmd, ctx, msg, handled, deferred);
    if (!handled) {
        ok = false;
        msg = "Onbekend commando";
    }
    if (deferred) return; // completed later by the async job
    if (!ok) log::warn("command {} failed: {}", commandTypeName(cmd.type), msg);
    queue.complete(cmd.id, ok, std::move(msg));
}

void FeatureManager::suspend(CommandQueue& queue, const char* reason) {
    lastRapidShotMs_.reset();
    lastParachuteCheckMs_.reset();
    vehicleOccupancy_ = {};
    cancelSpawn(queue, reason);
    cancelTeleport(queue, reason);
    // Handles may become invalid across loading screens/switches: revert what
    // we can now (entities still exist) and forget the rest. Toggles stay as the
    // user's desired state and are re-applied to the new handles on resume.
    revertPlayer(true);
    revertWeapons();
    revertVehicle();
    revertWorld();
}

void FeatureManager::restoreDefaults(const TickContext* ctx) {
    for (int i = 0; i < kToggleCount; ++i) setToggle(static_cast<Toggle>(i), false, ctx);
    revertPlayer(true);
    revertWeapons();
    revertVehicle();
    revertWorld();
    runSpeed_ = 1.0f;
    timeScale_ = 0.5f;
    rapidFireIntervalMs_ = kDefaultRapidFireIntervalMs;
}

void FeatureManager::fillSnapshot(GameSnapshot& s) const {
    s.toggles = toggles_;
    s.runSpeedMultiplier = runSpeed_;
    s.timeScale = timeScale_;
    s.rapidFireIntervalMs = rapidFireIntervalMs_;
    s.spawnedVehicleCount = static_cast<int>(spawnedVehicles_.size());
}

void FeatureManager::applySettings(const std::array<bool, kToggleCount>& toggles, float runSpeed, float timeScale, int rapidFireIntervalMs) {
    for (int i = 0; i < kToggleCount; ++i) setToggle(static_cast<Toggle>(i), toggles[i], nullptr);
    if (runSpeed_ != runSpeed) {
        runSpeed_ = runSpeed;
        runSpeedApplied_ = false;
    }
    timeScale_ = timeScale;
    rapidFireIntervalMs_ = rapidFireIntervalMs;
}

} // namespace trainer::features
