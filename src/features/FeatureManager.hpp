#pragma once
// Game-thread only. Owns continuous features (toggles), one-shot command
// execution and the bookkeeping needed to undo only what the trainer changed.
#include "core/CommandQueue.hpp"
#include "core/GameSnapshot.hpp"
#include "core/TeleportMath.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace trainer::features {

struct TickContext {
    int player = 0;     // Player index
    int ped = 0;        // Ped handle, validated this tick
    int vehicle = 0;    // current vehicle or 0
    bool isDriver = false;
    Character character = Character::Unknown;
    std::uint32_t nowMs = 0;
    bool onMission = false;
};

class FeatureManager {
public:
    // Called every tick while the session is StoryReady.
    void tick(const TickContext& ctx, CommandQueue& queue, bool menuOpen);
    // Executes (or starts, for async commands) one command.
    void execute(const Command& cmd, const TickContext& ctx, CommandQueue& queue);
    // Session left StoryReady (loading, switch, death, multiplayer, shutdown):
    // cancel async work and revert persistent effects that are safe to revert.
    void suspend(CommandQueue& queue, const char* reason);
    // Revert every temporary effect the trainer applied and switch toggles off.
    // Never touches money, weapons, saves or spawned vehicles.
    void restoreDefaults(const TickContext* ctx);

    void fillSnapshot(GameSnapshot& s) const;
    void applySettings(const std::array<bool, kToggleCount>& toggles, float runSpeed, float timeScale, int rapidFireIntervalMs);
    bool toggle(Toggle t) const { return toggles_[static_cast<int>(t)]; }

private:
    // --- Player.cpp
    void tickPlayer(const TickContext& ctx);
    void revertPlayer(bool pedStillValid);
    bool execPlayer(const Command& cmd, const TickContext& ctx, std::string& msg, bool& handled);
    // --- Weapons.cpp
    void tickWeapons(const TickContext& ctx);
    void tickRapidFire(const TickContext& ctx, bool menuOpen);
    void revertWeapons();
    bool execWeapons(const Command& cmd, const TickContext& ctx, std::string& msg, bool& handled);
    // --- Vehicle.cpp
    void tickVehicle(const TickContext& ctx, CommandQueue& queue);
    void revertVehicle();
    bool execVehicle(const Command& cmd, const TickContext& ctx, CommandQueue& queue, std::string& msg, bool& handled, bool& deferred);
    void cancelSpawn(CommandQueue& queue, const char* reason);
    // --- World.cpp
    void tickWorld(const TickContext& ctx);
    void revertWorld();
    bool execWorld(const Command& cmd, std::string& msg, bool& handled);
    // --- Money.cpp
    bool execMoney(const Command& cmd, const TickContext& ctx, std::string& msg, bool& handled);
    // --- Teleport.cpp
    void tickTeleport(const TickContext& ctx, CommandQueue& queue);
    bool execTeleport(const Command& cmd, const TickContext& ctx, std::string& msg, bool& handled, bool& deferred);
    void cancelTeleport(CommandQueue& queue, const char* reason);

    void setToggle(Toggle t, bool on, const TickContext* ctx);

    std::array<bool, kToggleCount> toggles_{};
    float runSpeed_ = 1.0f;          // desired sprint multiplier (1.0 .. 1.49)
    float timeScale_ = 0.5f;         // desired slow-motion scale (0.1 .. 1.0)

    // Bookkeeping of what we changed, per entity handle
    std::optional<std::uint32_t> lastParachuteCheckMs_;
    int godPed_ = 0;                 // ped we made invincible
    int invisiblePed_ = 0;           // ped we made invisible
    int noReloadPed_ = 0;
    int rapidFireIntervalMs_ = kDefaultRapidFireIntervalMs;
    std::optional<std::uint32_t> lastRapidShotMs_;
    std::vector<std::uint32_t> infiniteAmmoWeapons_;
    int infiniteAmmoPed_ = 0;
    int godVehicle_ = 0;             // vehicle we made invincible
    bool runSpeedApplied_ = false;
    int runSpeedPlayer_ = 0;
    bool clockPaused_ = false;
    bool timeScaleApplied_ = false;

    // Async vehicle spawn
    struct SpawnJob {
        std::uint64_t cmdId = 0;
        std::uint32_t model = 0;
        std::string modelName, plate;
        bool warpIn = false;
        int primary = -1, secondary = -1;
        std::uint32_t startMs = 0;
    };
    std::optional<SpawnJob> spawn_;
    std::vector<int> spawnedVehicles_;
    struct VehicleOccupancy {
        int ped = 0;
        int vehicle = 0;
        std::uint32_t model = 0;
        std::optional<std::uint32_t> exitInputMs;
    };
    VehicleOccupancy vehicleOccupancy_;

    // Async teleport
    struct TeleportJob {
        std::uint64_t cmdId = 0;
        int entity = 0;
        float x = 0, y = 0, fallbackZ = 0;
        bool hasFallbackZ = false;
        float originX = 0, originY = 0, originZ = 0;
        teleport::GroundProbe probe;
    };
    std::optional<TeleportJob> teleport_;
};

} // namespace trainer::features
