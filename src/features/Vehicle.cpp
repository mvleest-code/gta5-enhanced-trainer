#include "core/Catalog.hpp"
#include "core/Joaat.hpp"
#include "core/Logger.hpp"
#include "features/FeatureManager.hpp"
#include "game/Natives.generated.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace trainer::features {

using namespace native;

namespace {
constexpr std::uint32_t kModelTimeoutMs = 5000;
constexpr std::size_t kMaxSpawned = 10;
constexpr float kSpawnDistance = 5.0f;
constexpr int kPlayerControl = 0;
constexpr int kVehicleExitControl = 75;
constexpr std::uint32_t kExitInputWindowMs = 2000;
} // namespace

void FeatureManager::tickVehicle(const TickContext& c, CommandQueue& queue) {
    auto& occupancy = vehicleOccupancy_;
    if (occupancy.ped != c.ped) occupancy = {};
    if ((occupancy.vehicle || c.vehicle) &&
        (PAD::IS_CONTROL_PRESSED(kPlayerControl, kVehicleExitControl) ||
         PAD::IS_DISABLED_CONTROL_PRESSED(kPlayerControl, kVehicleExitControl))) {
        occupancy.exitInputMs = c.nowMs;
    }
    if (occupancy.vehicle && !c.vehicle) {
        const auto model = VEHICLE::GET_DISPLAY_NAME_FROM_VEHICLE_MODEL(occupancy.model);
        const bool recentInput = occupancy.exitInputMs && c.nowMs - *occupancy.exitInputMs <= kExitInputWindowMs;
        const bool stillExists = ENTITY::DOES_ENTITY_EXIST(occupancy.vehicle) != FALSE;
        const bool spawned = std::find(spawnedVehicles_.begin(), spawnedVehicles_.end(), occupancy.vehicle) != spawnedVehicles_.end();
        log::info("vehicle exit: {} (0x{:08X}, handle {}), trainer spawn={}, exists={}, exit input within 2s={}",
                  model ? model : "unknown", occupancy.model, occupancy.vehicle, spawned, stillExists, recentInput);
    }
    if (c.vehicle != occupancy.vehicle) {
        occupancy = {c.ped, c.vehicle, c.vehicle ? ENTITY::GET_ENTITY_MODEL(c.vehicle) : 0, std::nullopt};
    }

    // Vehicle god mode follows the vehicle the player currently drives.
    if (toggles_[static_cast<int>(Toggle::VehicleGodMode)]) {
        const int target = (c.vehicle && c.isDriver) ? c.vehicle : 0;
        if (target != godVehicle_) {
            revertVehicle();
            if (target) {
                ENTITY::SET_ENTITY_INVINCIBLE(target, TRUE, FALSE);
                godVehicle_ = target;
            }
        } else if (target) {
            ENTITY::SET_ENTITY_INVINCIBLE(target, TRUE, FALSE);
        }
    }

    // Forget spawned vehicles the game already removed.
    std::erase_if(spawnedVehicles_, [](int v) {
        if (ENTITY::DOES_ENTITY_EXIST(v)) return false;
        log::info("spawned vehicle no longer exists (handle {})", v);
        return true;
    });

    if (!spawn_) return;
    SpawnJob& job = *spawn_;
    if (c.nowMs - job.startMs > kModelTimeoutMs) {
        STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(job.model);
        queue.complete(job.cmdId, false, "Model laden duurde langer dan 5 s: " + job.modelName);
        log::warn("spawn timeout for {}", job.modelName);
        spawn_.reset();
        return;
    }
    if (!STREAMING::HAS_MODEL_LOADED(job.model)) {
        STREAMING::REQUEST_MODEL(job.model);
        return; // bounded wait: checked again next tick, no busy loop
    }

    const Vector3 pos = ENTITY::GET_ENTITY_COORDS(c.ped, TRUE);
    const float heading = ENTITY::GET_ENTITY_HEADING(c.ped);
    const float rad = heading * std::numbers::pi_v<float> / 180.0f;
    const float x = pos.x - std::sin(rad) * kSpawnDistance;
    const float y = pos.y + std::cos(rad) * kSpawnDistance;

    Vehicle veh = VEHICLE::CREATE_VEHICLE(job.model, x, y, pos.z + 0.5f, heading, FALSE, FALSE, FALSE);
    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(job.model);
    if (!veh || !ENTITY::DOES_ENTITY_EXIST(veh)) {
        queue.complete(job.cmdId, false, "CREATE_VEHICLE faalde voor " + job.modelName);
        spawn_.reset();
        return;
    }
    VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(veh, 5.0f);
    if (job.primary >= 0 && job.secondary >= 0) VEHICLE::SET_VEHICLE_COLOURS(veh, job.primary, job.secondary);
    if (!job.plate.empty()) VEHICLE::SET_VEHICLE_NUMBER_PLATE_TEXT(veh, job.plate.c_str());
    if (job.warpIn) PED::SET_PED_INTO_VEHICLE(c.ped, veh, -1);
    spawnedVehicles_.push_back(veh);
    log::info("spawned {} (handle {})", job.modelName, veh);
    queue.complete(job.cmdId, true, job.modelName + " gespawnd");
    spawn_.reset();
}

void FeatureManager::revertVehicle() {
    if (godVehicle_ && ENTITY::DOES_ENTITY_EXIST(godVehicle_)) ENTITY::SET_ENTITY_INVINCIBLE(godVehicle_, FALSE, FALSE);
    godVehicle_ = 0;
}

void FeatureManager::cancelSpawn(CommandQueue& queue, const char* reason) {
    if (!spawn_) return;
    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(spawn_->model);
    queue.complete(spawn_->cmdId, false, std::string("Spawn geannuleerd: ") + reason);
    spawn_.reset();
}

bool FeatureManager::execVehicle(const Command& cmd, const TickContext& c, CommandQueue& queue, std::string& msg,
                                 bool& handled, bool& deferred) {
    (void)queue;
    switch (cmd.type) {
    case CommandType::BoostAircraft: {
        handled = true;
        if (!c.vehicle || !c.isDriver || !ENTITY::IS_ENTITY_IN_AIR(c.vehicle)) {
            msg = "Bestuur eerst een vliegtuig of helikopter in de lucht";
            return false;
        }
        const Hash model = ENTITY::GET_ENTITY_MODEL(c.vehicle);
        if (!VEHICLE::IS_THIS_MODEL_A_PLANE(model) && !VEHICLE::IS_THIS_MODEL_A_HELI(model)) {
            msg = "Vluchtboost is voor vliegtuigen en helikopters";
            return false;
        }

        constexpr float maxBoostSpeed = 300.0f; // m/s (1080 km/h)
        if (ENTITY::GET_ENTITY_SPEED(c.vehicle) >= maxBoostSpeed) {
            msg = "Maximale boostsnelheid bereikt";
            return false;
        }
        const float step = static_cast<float>(std::clamp(cmd.i[0], kMinFlightBoost, kMaxFlightBoost));
        const Vector3 forward = ENTITY::GET_ENTITY_FORWARD_VECTOR(c.vehicle);
        const Vector3 velocity = ENTITY::GET_ENTITY_VELOCITY(c.vehicle);
        const Vector3 boosted{
            velocity.x + forward.x * step,
            velocity.y + forward.y * step,
            velocity.z + forward.z * step
        };
        const float speed = std::hypot(boosted.x, boosted.y, boosted.z);
        const float scale = speed > maxBoostSpeed ? maxBoostSpeed / speed : 1.0f;
        ENTITY::SET_ENTITY_VELOCITY(c.vehicle, boosted.x * scale, boosted.y * scale, boosted.z * scale);
        msg = "Vluchtboost toegepast";
        return true;
    }
    case CommandType::RepairVehicle:
    case CommandType::WashVehicle: {
        handled = true;
        if (!c.vehicle) {
            msg = "Niet in een voertuig";
            return false;
        }
        if (cmd.type == CommandType::RepairVehicle) {
            VEHICLE::SET_VEHICLE_FIXED(c.vehicle);
            VEHICLE::SET_VEHICLE_DEFORMATION_FIXED(c.vehicle);
            msg = "Voertuig gerepareerd";
        } else {
            VEHICLE::SET_VEHICLE_DIRT_LEVEL(c.vehicle, 0.0f);
            msg = "Voertuig gewassen";
        }
        return true;
    }
    case CommandType::SpawnVehicle: {
        handled = true;
        if (spawn_) {
            msg = "Er wordt al een voertuig gespawnd";
            return false;
        }
        if (spawnedVehicles_.size() >= kMaxSpawned) {
            msg = "Maximaal 10 gespawnde voertuigen; ruim eerst op";
            return false;
        }
        if (!catalog::isValidModelName(cmd.text)) {
            msg = "Ongeldige modelnaam";
            return false;
        }
        const Hash model = joaat(cmd.text);
        if (!STREAMING::IS_MODEL_IN_CDIMAGE(model) || !STREAMING::IS_MODEL_A_VEHICLE(model)) {
            msg = "Geen geldig voertuigmodel: " + cmd.text;
            return false;
        }
        std::string plate = cmd.text2.substr(0, 8);
        std::erase_if(plate, [](char ch) { return !(std::isalnum(static_cast<unsigned char>(ch)) || ch == ' '); });
        STREAMING::REQUEST_MODEL(model);
        spawn_ = SpawnJob{cmd.id, model, cmd.text, plate, cmd.flag,
                          std::clamp(cmd.i[0], -1, 160), std::clamp(cmd.i[1], -1, 160), c.nowMs};
        deferred = true;
        return true;
    }
    case CommandType::DeleteSpawnedVehicles: {
        handled = true;
        int deleted = 0;
        for (int v : spawnedVehicles_) {
            if (!ENTITY::DOES_ENTITY_EXIST(v)) continue;
            if (v == c.vehicle) continue; // never delete the car the player sits in
            Vehicle handle = v;
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(handle, TRUE, TRUE);
            VEHICLE::DELETE_VEHICLE(&handle);
            ++deleted;
        }
        std::erase_if(spawnedVehicles_, [&](int v) { return v != c.vehicle || !ENTITY::DOES_ENTITY_EXIST(v); });
        msg = std::to_string(deleted) + " gespawnde voertuigen verwijderd";
        return true;
    }
    default:
        return false;
    }
}

} // namespace trainer::features
