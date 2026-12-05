#include "core/Logger.hpp"
#include "core/TeleportMath.hpp"
#include "features/FeatureManager.hpp"
#include "game/Natives.generated.hpp"

#include <format>

namespace trainer::features {

using namespace native;

namespace {
constexpr int kWaypointBlipSprite = 8;

void moveEntity(int entity, float x, float y, float z) {
    ENTITY::SET_ENTITY_COORDS(entity, x, y, z, FALSE, FALSE, FALSE, FALSE);
}
} // namespace

// The player (or the vehicle they drive - never both separately) is moved to
// the target X/Y at a high Z so collision streams in; each tick the ground is
// probed. On success it's placed on the ground; on timeout it returns to the
// original position (or a known-safe preset Z).
void FeatureManager::tickTeleport(const TickContext& c, CommandQueue& queue) {
    if (!teleport_) return;
    TeleportJob& j = *teleport_;
    if (!ENTITY::DOES_ENTITY_EXIST(j.entity)) {
        queue.complete(j.cmdId, false, "Entity verdwenen tijdens teleport");
        teleport_.reset();
        return;
    }
    const float probeZ = j.probe.currentProbeZ();
    STREAMING::REQUEST_COLLISION_AT_COORD(j.x, j.y, probeZ);
    moveEntity(j.entity, j.x, j.y, probeZ);
    float ground = 0.0f;
    const bool found = MISC::GET_GROUND_Z_FOR_3D_COORD(j.x, j.y, probeZ, &ground, FALSE, FALSE);
    j.probe.feed(found != FALSE, ground, c.nowMs);

    using Phase = teleport::GroundProbe::Phase;
    if (j.probe.phase() == Phase::Done) {
        moveEntity(j.entity, j.x, j.y, *j.probe.resultZ() + 1.0f);
        queue.complete(j.cmdId, true, std::format("Geteleporteerd naar {:.0f}, {:.0f}, {:.0f}", j.x, j.y, *j.probe.resultZ()));
        teleport_.reset();
    } else if (j.probe.phase() == Phase::Failed) {
        if (j.hasFallbackZ) {
            moveEntity(j.entity, j.x, j.y, j.fallbackZ);
            queue.complete(j.cmdId, true, "Grond niet gevonden; preset-hoogte gebruikt");
        } else {
            moveEntity(j.entity, j.originX, j.originY, j.originZ);
            queue.complete(j.cmdId, false, "Geen veilige grond gevonden (timeout); teruggezet");
        }
        teleport_.reset();
    }
}

void FeatureManager::cancelTeleport(CommandQueue& queue, const char* reason) {
    if (!teleport_) return;
    if (ENTITY::DOES_ENTITY_EXIST(teleport_->entity))
        moveEntity(teleport_->entity, teleport_->originX, teleport_->originY, teleport_->originZ);
    queue.complete(teleport_->cmdId, false, std::string("Teleport geannuleerd: ") + reason);
    teleport_.reset();
}

bool FeatureManager::execTeleport(const Command& cmd, const TickContext& c, std::string& msg, bool& handled, bool& deferred) {
    if (cmd.type != CommandType::TeleportWaypoint && cmd.type != CommandType::TeleportCoords) return false;
    handled = true;
    if (teleport_) {
        msg = "Er loopt al een teleport";
        return false;
    }
    float x = 0, y = 0, z = 0;
    bool hasZ = false;
    if (cmd.type == CommandType::TeleportWaypoint) {
        if (!HUD::IS_WAYPOINT_ACTIVE()) {
            msg = "Geen waypoint gezet";
            return false;
        }
        const Blip blip = HUD::GET_FIRST_BLIP_INFO_ID(kWaypointBlipSprite);
        if (!HUD::DOES_BLIP_EXIST(blip)) {
            msg = "Waypoint-blip niet gevonden";
            return false;
        }
        const Vector3 v = HUD::GET_BLIP_INFO_ID_COORD(blip);
        x = v.x;
        y = v.y;
    } else {
        x = cmd.f[0];
        y = cmd.f[1];
        z = cmd.f[2];
        hasZ = !cmd.flag;
    }
    if (!teleport::isWithinWorld(x, y, hasZ ? z : 0.0f)) {
        msg = "Ongeldige of te verre coordinaten";
        return false;
    }
    const int entity = (c.vehicle && c.isDriver) ? c.vehicle : c.ped;
    const Vector3 origin = ENTITY::GET_ENTITY_COORDS(entity, TRUE);
    TeleportJob job;
    job.cmdId = cmd.id;
    job.entity = entity;
    job.x = x;
    job.y = y;
    job.fallbackZ = z;
    job.hasFallbackZ = hasZ;
    job.originX = origin.x;
    job.originY = origin.y;
    job.originZ = origin.z;
    job.probe.start(x, y, c.nowMs);
    teleport_ = std::move(job);
    deferred = true;
    log::info("teleport started to {:.1f},{:.1f}", x, y);
    return true;
}

} // namespace trainer::features
