#include "core/CommandQueue.hpp"

#include <algorithm>

namespace trainer {

const char* sessionStateName(SessionState s) {
    switch (s) {
    case SessionState::NotReady: return "NotReady";
    case SessionState::StoryReady: return "StoryReady";
    case SessionState::Suspended: return "Suspended";
    case SessionState::Shutdown: return "Shutdown";
    }
    return "?";
}

const char* characterName(Character c) {
    switch (c) {
    case Character::Michael: return "Michael";
    case Character::Franklin: return "Franklin";
    case Character::Trevor: return "Trevor";
    default: return "Onbekend";
    }
}

const char* toggleName(Toggle t) {
    switch (t) {
    case Toggle::GodMode: return "God mode";
    case Toggle::InfiniteStamina: return "Unlimited stamina";
    case Toggle::NeverWanted: return "Never wanted";
    case Toggle::SuperJump: return "Super jump";
    case Toggle::FastRun: return "Fast run";
    case Toggle::Invisible: return "Invisible";
    case Toggle::InfiniteAmmo: return "Infinite ammo";
    case Toggle::NoReload: return "No reload";
    case Toggle::RapidFire: return "Snelvuur";
    case Toggle::AutoParachute: return "Parachute automatisch aanvullen";
    case Toggle::VehicleGodMode: return "Vehicle god mode";
    case Toggle::FreezeClock: return "Freeze time";
    case Toggle::SlowMotion: return "Slow motion";
    default: return "?";
    }
}

const char* commandTypeName(CommandType t) {
    switch (t) {
    case CommandType::SetToggle: return "Toggle";
    case CommandType::SetRunSpeed: return "Run speed";
    case CommandType::SetRapidFireInterval: return "Rapid-fire interval";
    case CommandType::SetTimeScale: return "Time scale";
    case CommandType::HealPlayer: return "Heal player";
    case CommandType::GiveParachute: return "Parachute geven";
    case CommandType::SetArmour: return "Set armour";
    case CommandType::ClearWanted: return "Clear wanted";
    case CommandType::SetWanted: return "Set wanted";
    case CommandType::Money: return "Money";
    case CommandType::GiveWeapon: return "Give weapon";
    case CommandType::GiveAllWeapons: return "Give all weapons";
    case CommandType::UpgradeOwnedWeapons: return "Upgrade owned weapons";
    case CommandType::FitWeaponComponent: return "Fit weapon component";
    case CommandType::SetWeaponTint: return "Set weapon tint";
    case CommandType::RefillAmmo: return "Refill ammo";
    case CommandType::BoostAircraft: return "Vluchtboost";
    case CommandType::RepairVehicle: return "Repair vehicle";
    case CommandType::WashVehicle: return "Wash vehicle";
    case CommandType::SpawnVehicle: return "Spawn vehicle";
    case CommandType::DeleteSpawnedVehicles: return "Delete spawned vehicles";
    case CommandType::SetClock: return "Set time";
    case CommandType::SetWeather: return "Set weather";
    case CommandType::ClearWeather: return "Clear weather";
    case CommandType::TeleportWaypoint: return "Teleport to waypoint";
    case CommandType::TeleportCoords: return "Teleport";
    case CommandType::RestoreDefaults: return "Restore defaults";
    }
    return "?";
}

const char* commandStatusName(CommandStatus s) {
    switch (s) {
    case CommandStatus::Pending: return "pending";
    case CommandStatus::Running: return "running";
    case CommandStatus::Success: return "success";
    case CommandStatus::Failed: return "failed";
    case CommandStatus::Cancelled: return "cancelled";
    }
    return "?";
}

CommandQueue::CommandQueue(std::size_t capacity, std::size_t resultHistory)
    : capacity_(std::max<std::size_t>(1, capacity)), resultHistory_(std::max<std::size_t>(1, resultHistory)) {}

void CommandQueue::recordLocked(CommandResult r) {
    auto it = std::find_if(results_.begin(), results_.end(), [&](const CommandResult& x) { return x.id == r.id; });
    if (it != results_.end()) {
        *it = std::move(r);
        return;
    }
    results_.push_back(std::move(r));
    while (results_.size() > resultHistory_) results_.pop_front();
}

std::optional<std::uint64_t> CommandQueue::push(Command cmd) {
    std::lock_guard lock(mutex_);
    if (!accepting_ || queue_.size() >= capacity_) {
        ++dropped_;
        return std::nullopt;
    }
    cmd.id = nextId_++;
    recordLocked({cmd.id, cmd.type, CommandStatus::Pending, {}});
    queue_.push_back(std::move(cmd));
    return queue_.back().id;
}

std::vector<Command> CommandQueue::drain(std::size_t max) {
    std::lock_guard lock(mutex_);
    std::vector<Command> out;
    while (!queue_.empty() && out.size() < max) {
        out.push_back(std::move(queue_.front()));
        queue_.pop_front();
        recordLocked({out.back().id, out.back().type, CommandStatus::Running, {}});
    }
    return out;
}

void CommandQueue::complete(std::uint64_t id, bool success, std::string message) {
    std::lock_guard lock(mutex_);
    auto it = std::find_if(results_.begin(), results_.end(), [&](const CommandResult& x) { return x.id == id; });
    const CommandType type = it != results_.end() ? it->type : CommandType::HealPlayer;
    recordLocked({id, type, success ? CommandStatus::Success : CommandStatus::Failed, std::move(message)});
}

void CommandQueue::setAccepting(bool accepting, const char* reason) {
    std::lock_guard lock(mutex_);
    accepting_ = accepting;
    if (!accepting) {
        for (const Command& c : queue_)
            recordLocked({c.id, c.type, CommandStatus::Cancelled, reason ? reason : "session not ready"});
        queue_.clear();
    }
}

bool CommandQueue::accepting() const {
    std::lock_guard lock(mutex_);
    return accepting_;
}

std::size_t CommandQueue::size() const {
    std::lock_guard lock(mutex_);
    return queue_.size();
}

std::optional<CommandResult> CommandQueue::result(std::uint64_t id) const {
    std::lock_guard lock(mutex_);
    for (const auto& r : results_)
        if (r.id == id) return r;
    return std::nullopt;
}

std::optional<CommandResult> CommandQueue::latest() const {
    std::lock_guard lock(mutex_);
    if (results_.empty()) return std::nullopt;
    return *std::max_element(results_.begin(), results_.end(),
                             [](const CommandResult& a, const CommandResult& b) { return a.id < b.id; });
}

std::vector<CommandResult> CommandQueue::history() const {
    std::lock_guard lock(mutex_);
    return {results_.begin(), results_.end()};
}

std::uint64_t CommandQueue::droppedCount() const {
    std::lock_guard lock(mutex_);
    return dropped_;
}

} // namespace trainer
