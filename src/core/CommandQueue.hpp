#pragma once
#include "core/GameSnapshot.hpp"
#include "core/MoneyMath.hpp"

#include <cstdint>
#include <deque>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace trainer {

enum class CommandType {
    SetToggle,          // toggle, flag
    SetRunSpeed,        // f[0]
    SetRapidFireInterval, // i[0], in milliseconds
    SetTimeScale,       // f[0]
    HealPlayer,
    GiveParachute,
    SetArmour,          // i[0]
    ClearWanted,
    SetWanted,          // i[0]
    Money,              // moneyOp, amount
    GiveWeapon,         // text, flag = fit upgrades
    GiveAllWeapons,     // flag = fit upgrades
    UpgradeOwnedWeapons,
    FitWeaponComponent, // weaponHash, i[0] = catalog index
    SetWeaponTint,      // weaponHash, i[0] = tint index
    RefillAmmo,
    BoostAircraft,      // i[0], in m/s
    RepairVehicle,
    WashVehicle,
    SpawnVehicle,       // text=model, flag=warp into, i[0]/i[1]=colours (-1 = keep), text2=plate
    DeleteSpawnedVehicles,
    SetClock,           // i[0]=hour, i[1]=minute
    SetWeather,         // text
    ClearWeather,
    TeleportWaypoint,
    TeleportCoords,     // f[0..2], flag = require ground probe (no fallback altitude)
    RestoreDefaults,
};
const char* commandTypeName(CommandType t);

struct Command {
    std::uint64_t id = 0;
    CommandType type = CommandType::HealPlayer;
    Toggle toggle = Toggle::GodMode;
    bool flag = false;
    std::uint32_t weaponHash = 0;
    int i[2] = {0, 0};
    float f[3] = {0, 0, 0};
    money::Op moneyOp = money::Op::Add;
    std::int64_t amount = 0;
    std::string text, text2;
};

enum class CommandStatus { Pending, Running, Success, Failed, Cancelled };
const char* commandStatusName(CommandStatus s);

struct CommandResult {
    std::uint64_t id = 0;
    CommandType type = CommandType::HealPlayer;
    CommandStatus status = CommandStatus::Pending;
    std::string message;
};

// Bounded MPSC queue: UI thread(s) push, the game (script) thread drains.
// The render thread never executes natives; it only pushes commands.
class CommandQueue {
public:
    explicit CommandQueue(std::size_t capacity = 64, std::size_t resultHistory = 32);

    // Returns the command id, or nullopt when full or not accepting (session not ready).
    std::optional<std::uint64_t> push(Command cmd);
    // Game thread: take up to `max` commands. Marks them Running.
    std::vector<Command> drain(std::size_t max = 8);
    // Game thread: report the final outcome.
    void complete(std::uint64_t id, bool success, std::string message);

    // Session guard: stop accepting and cancel everything still queued.
    void setAccepting(bool accepting, const char* reason = nullptr);
    bool accepting() const;

    std::size_t size() const;
    std::size_t capacity() const { return capacity_; }
    std::optional<CommandResult> result(std::uint64_t id) const;
    std::optional<CommandResult> latest() const;
    std::vector<CommandResult> history() const;
    std::uint64_t droppedCount() const;

private:
    void recordLocked(CommandResult r);

    mutable std::mutex mutex_;
    std::deque<Command> queue_;
    std::deque<CommandResult> results_;
    std::size_t capacity_;
    std::size_t resultHistory_;
    std::uint64_t nextId_ = 1;
    std::uint64_t dropped_ = 0;
    bool accepting_ = false;
};

} // namespace trainer
