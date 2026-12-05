#pragma once
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace trainer {

enum class SessionState { NotReady, StoryReady, Suspended, Shutdown };
const char* sessionStateName(SessionState s);

enum class Character { Unknown, Michael, Franklin, Trevor };
const char* characterName(Character c);

// Continuous (per-tick) features owned by the game thread.
inline constexpr int kMinRapidFireIntervalMs = 0;
inline constexpr int kMaxRapidFireIntervalMs = 500;
inline constexpr int kDefaultRapidFireIntervalMs = 0;
inline constexpr int kMinFlightBoost = 5; // m/s added per activation
inline constexpr int kMaxFlightBoost = 150;
inline constexpr int kDefaultFlightBoost = 90;

enum class Toggle : int {
    GodMode, InfiniteStamina, NeverWanted, SuperJump, FastRun, Invisible,
    InfiniteAmmo, NoReload, VehicleGodMode, FreezeClock, SlowMotion, RapidFire, AutoParachute,
    Count
};
inline constexpr int kToggleCount = static_cast<int>(Toggle::Count);
const char* toggleName(Toggle t);

struct Vec3 { float x = 0, y = 0, z = 0; };

struct VehicleInfo {
    std::string displayName;   // copied string, never a game pointer
    bool engineRunning = false;
    bool isDriver = false;
};

struct WeaponInfo {
    std::uint32_t hash = 0;
    std::string label;         // from catalog when known, else hex
    std::optional<int> clipAmmo;
    std::optional<int> totalAmmo;
    int tintCount = 0;
    int tint = 0;
    std::vector<int> availableUpgrades;
};

// Immutable, copyable value published by the game thread for the render thread.
// Contains no pointers into game memory. Unavailable values are std::nullopt.
struct GameSnapshot {
    std::uint64_t generation = 0;
    std::uint32_t gameTimerMs = 0;
    SessionState session = SessionState::NotReady;
    std::string sessionReason;           // why not ready / suspended

    // Display gating (HUD hides in these by default)
    bool cutscene = false;
    bool pauseMenu = false;
    bool loading = false;
    bool onMission = false;
    bool holdingWeapon = false;

    Character character = Character::Unknown;
    std::optional<int> health, maxHealth, armour, maxArmour;
    std::optional<std::int64_t> cash;
    std::optional<int> wantedLevel;
    std::optional<Vec3> position;
    std::optional<float> heading;
    bool inVehicle = false;
    std::optional<float> speedMs;
    std::optional<VehicleInfo> vehicle;
    // Estimated stock speeds in km/h, indexed by catalog::vehicles().
    std::shared_ptr<const std::vector<float>> vehicleTopSpeeds;
    std::optional<WeaponInfo> weapon;
    std::optional<int> clockHours, clockMinutes;
    std::string street, zone;

    std::array<bool, kToggleCount> toggles{};
    float runSpeedMultiplier = 1.0f;
    float timeScale = 1.0f;
    int rapidFireIntervalMs = kDefaultRapidFireIntervalMs;
    int spawnedVehicleCount = 0;
    bool waypointActive = false;
};

} // namespace trainer
