#include "game/GameBridge.hpp"

#include "core/Catalog.hpp"
#include "core/Joaat.hpp"
#include "game/Characters.hpp"
#include "game/Natives.generated.hpp"

#include <algorithm>
#include <cmath>
#include <format>

namespace trainer::bridge {

using namespace native;

namespace {

std::string safeString(const char* s, std::size_t max = 64) {
    if (!s) return {};
    std::string out;
    for (std::size_t i = 0; i < max && s[i]; ++i) out.push_back(s[i]);
    return out;
}

// Resolves a GXT label (zone code, vehicle display name) to localized text.
std::string labelText(const char* label) {
    if (!label || !*label) return {};
    std::string text = safeString(HUD::GET_FILENAME_FOR_AUDIO_CONVERSATION(label));
    if (text.empty() || text == "NULL") return safeString(label);
    return text;
}

std::string weaponLabel(Hash h) {
    for (const auto& w : catalog::weapons())
        if (joaat(w.name) == h) return std::string(w.label);
    return std::format("0x{:08X}", h);
}

} // namespace

SessionProbe probeSession(bool versionSupported) {
    SessionProbe p;
    p.versionSupported = versionSupported;
    p.nowMs = static_cast<std::uint32_t>(MISC::GET_GAME_TIMER());
    p.networkSessionActive = NETWORK::NETWORK_IS_SESSION_ACTIVE() != FALSE;
    p.networkGameInProgress = NETWORK::NETWORK_IS_GAME_IN_PROGRESS() != FALSE;
    p.networkInSession = NETWORK::NETWORK_IS_IN_SESSION() != FALSE;
    p.loadingScreen = DLC::GET_IS_LOADING_SCREEN_ACTIVE() != FALSE;
    p.playerSwitching = STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS() != FALSE;
    const Player player = PLAYER::PLAYER_ID();
    p.playerPlaying = PLAYER::IS_PLAYER_PLAYING(player) != FALSE;
    const Ped ped = PLAYER::PLAYER_PED_ID();
    p.playerPedExists = ped != 0 && ENTITY::DOES_ENTITY_EXIST(ped) != FALSE;
    p.screenFadedOut = CAMERA::IS_SCREEN_FADED_OUT() != FALSE;
    return p;
}

bool buildTickContext(features::TickContext& c) {
    c.player = PLAYER::PLAYER_ID();
    c.ped = PLAYER::PLAYER_PED_ID();
    if (!c.ped || !ENTITY::DOES_ENTITY_EXIST(c.ped) || ENTITY::IS_ENTITY_DEAD(c.ped, FALSE)) return false;
    c.nowMs = static_cast<std::uint32_t>(MISC::GET_GAME_TIMER());
    c.character = characters::fromModelHash(ENTITY::GET_ENTITY_MODEL(c.ped));
    c.vehicle = 0;
    c.isDriver = false;
    if (PED::IS_PED_IN_ANY_VEHICLE(c.ped, FALSE)) {
        const Vehicle v = PED::GET_VEHICLE_PED_IS_IN(c.ped, FALSE);
        if (v && ENTITY::DOES_ENTITY_EXIST(v)) {
            c.vehicle = v;
            c.isDriver = VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, -1, FALSE) == c.ped;
        }
    }
    c.onMission = MISC::GET_MISSION_FLAG() != FALSE;
    return true;
}

void fillDisplayFlags(GameSnapshot& s) {
    s.cutscene = CUTSCENE::IS_CUTSCENE_PLAYING() != FALSE;
    s.pauseMenu = HUD::IS_PAUSE_MENU_ACTIVE() != FALSE;
    s.loading = DLC::GET_IS_LOADING_SCREEN_ACTIVE() != FALSE;
    s.onMission = MISC::GET_MISSION_FLAG() != FALSE;
}

bool isHoldingWeapon(const features::TickContext& ctx) {
    Hash weapon = 0;
    return WEAPON::GET_CURRENT_PED_WEAPON(ctx.ped, &weapon, TRUE) &&
           weapon != 0 && weapon != joaat("WEAPON_UNARMED");
}

void readVehicleTopSpeeds(std::vector<float>& speeds) {
    constexpr std::size_t kModelsPerSnapshot = 96;
    const auto models = catalog::vehicles();
    const auto end = std::min(models.size(), speeds.size() + kModelsPerSnapshot);
    for (auto i = speeds.size(); i < end; ++i) {
        const auto model = joaat(models[i].model);
        float speed = 0.0f;
        if (STREAMING::IS_MODEL_A_VEHICLE(model))
            speed = VEHICLE::GET_VEHICLE_MODEL_ESTIMATED_MAX_SPEED(model) * 3.6f;
        speeds.push_back(std::isfinite(speed) && speed > 0.0f ? speed : 0.0f);
    }
}

void fillSnapshot(GameSnapshot& s, const features::TickContext& c, bool slow) {
    s.character = c.character;
    s.health = ENTITY::GET_ENTITY_HEALTH(c.ped);
    s.maxHealth = ENTITY::GET_ENTITY_MAX_HEALTH(c.ped);
    s.armour = PED::GET_PED_ARMOUR(c.ped);
    s.maxArmour = PLAYER::GET_PLAYER_MAX_ARMOUR(c.player);
    s.wantedLevel = PLAYER::GET_PLAYER_WANTED_LEVEL(c.player);
    const Vector3 pos = ENTITY::GET_ENTITY_COORDS(c.ped, TRUE);
    s.position = Vec3{pos.x, pos.y, pos.z};
    s.heading = ENTITY::GET_ENTITY_HEADING(c.ped);
    s.inVehicle = c.vehicle != 0;
    s.waypointActive = HUD::IS_WAYPOINT_ACTIVE() != FALSE;

    if (c.vehicle) {
        s.speedMs = ENTITY::GET_ENTITY_SPEED(c.vehicle);
        VehicleInfo vi;
        vi.engineRunning = VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING(c.vehicle) != FALSE;
        vi.isDriver = c.isDriver;
        if (slow || !s.vehicle) vi.displayName = labelText(VEHICLE::GET_DISPLAY_NAME_FROM_VEHICLE_MODEL(ENTITY::GET_ENTITY_MODEL(c.vehicle)));
        else vi.displayName = s.vehicle->displayName;
        s.vehicle = std::move(vi);
    } else {
        s.speedMs = ENTITY::GET_ENTITY_SPEED(c.ped);
        s.vehicle.reset();
    }

    const Hash w = WEAPON::GET_SELECTED_PED_WEAPON(c.ped);
    if (w && w != joaat("WEAPON_UNARMED")) {
        WeaponInfo wi;
        wi.hash = w;
        wi.label = (s.weapon && s.weapon->hash == w) ? s.weapon->label : weaponLabel(w);
        int clip = 0;
        if (WEAPON::GET_AMMO_IN_CLIP(c.ped, w, &clip)) wi.clipAmmo = clip;
        wi.totalAmmo = WEAPON::GET_AMMO_IN_PED_WEAPON(c.ped, w);
        wi.tintCount = (s.weapon && s.weapon->hash == w) ? s.weapon->tintCount : WEAPON::GET_WEAPON_TINT_COUNT(w);
        if (wi.tintCount > 1) wi.tint = WEAPON::GET_PED_WEAPON_TINT_INDEX(c.ped, w);
        if (s.weapon && s.weapon->hash == w) {
            wi.availableUpgrades = std::move(s.weapon->availableUpgrades);
        } else {
            const auto upgrades = catalog::weaponUpgrades(w);
            for (std::size_t i = 0; i < upgrades.size(); ++i) {
                if (WEAPON::DOES_WEAPON_TAKE_WEAPON_COMPONENT(w, upgrades[i].component))
                    wi.availableUpgrades.push_back(static_cast<int>(i));
            }
        }
        s.weapon = std::move(wi);
    } else {
        s.weapon.reset();
    }

    if (!slow) return;
    s.clockHours = CLOCK::GET_CLOCK_HOURS();
    s.clockMinutes = CLOCK::GET_CLOCK_MINUTES();
    if (const auto stat = characters::cashStatHash(c.character)) {
        int cash = 0;
        if (STATS::STAT_GET_INT(*stat, &cash, -1)) s.cash = cash;
        else s.cash.reset();
    } else {
        s.cash.reset();
    }
    Hash street = 0, crossing = 0;
    PATH::GET_STREET_NAME_AT_COORD(pos.x, pos.y, pos.z, &street, &crossing);
    s.street = street ? safeString(HUD::GET_STREET_NAME_FROM_HASH_KEY(street)) : std::string{};
    s.zone = labelText(ZONE::GET_NAME_OF_ZONE(pos.x, pos.y, pos.z));
}

void disableGameControls() {
    PAD::DISABLE_ALL_CONTROL_ACTIONS(0); // PLAYER_CONTROL
    PAD::DISABLE_ALL_CONTROL_ACTIONS(1); // CAMERA_CONTROL
    PAD::DISABLE_ALL_CONTROL_ACTIONS(2); // FRONTEND_CONTROL (prevents pause menu on ESC)
}

} // namespace trainer::bridge
