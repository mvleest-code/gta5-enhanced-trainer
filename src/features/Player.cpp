#include "core/Joaat.hpp"
#include "features/FeatureManager.hpp"
#include "game/Natives.generated.hpp"

#include <algorithm>

namespace trainer::features {

using namespace native;

namespace {
constexpr Hash kParachute = joaat("GADGET_PARACHUTE");

bool ensureParachute(Ped ped) {
    if (WEAPON::HAS_PED_GOT_WEAPON(ped, kParachute, FALSE)) return true;

    // States 1-3 cover opening, gliding and falling after cutting the chute.
    if (PED::GET_PED_PARACHUTE_STATE(ped) > 0) return false;

    WEAPON::GIVE_WEAPON_TO_PED(ped, kParachute, 1, FALSE, FALSE);
    return WEAPON::HAS_PED_GOT_WEAPON(ped, kParachute, FALSE);
}
} // namespace

void FeatureManager::tickPlayer(const TickContext& c) {
    const auto on = [&](Toggle t) { return toggles_[static_cast<int>(t)]; };

    if (on(Toggle::AutoParachute) && (!lastParachuteCheckMs_ || c.nowMs - *lastParachuteCheckMs_ >= 250)) {
        lastParachuteCheckMs_ = c.nowMs;
        ensureParachute(c.ped);
    }

    // God mode: re-assert each tick (missions/scripts may reset it). Rebind on
    // respawn / character switch and release the previous ped.
    if (on(Toggle::GodMode)) {
        if (godPed_ && godPed_ != c.ped && ENTITY::DOES_ENTITY_EXIST(godPed_))
            ENTITY::SET_ENTITY_INVINCIBLE(godPed_, FALSE, FALSE);
        ENTITY::SET_ENTITY_INVINCIBLE(c.ped, TRUE, FALSE);
        godPed_ = c.ped;
    }
    if (on(Toggle::InfiniteStamina)) PLAYER::RESTORE_PLAYER_STAMINA(c.player, 1.0f);
    if (on(Toggle::NeverWanted) && PLAYER::GET_PLAYER_WANTED_LEVEL(c.player) > 0)
        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(c.player);
    if (on(Toggle::SuperJump)) MISC::SET_SUPER_JUMP_THIS_FRAME(c.player); // per-frame native
    if (on(Toggle::FastRun) && (!runSpeedApplied_ || runSpeedPlayer_ != c.player)) {
        PLAYER::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(c.player, runSpeed_); // max 1.49 per NativeDB
        runSpeedApplied_ = true;
        runSpeedPlayer_ = c.player;
    }
    if (on(Toggle::Invisible)) {
        if (invisiblePed_ && invisiblePed_ != c.ped && ENTITY::DOES_ENTITY_EXIST(invisiblePed_))
            ENTITY::SET_ENTITY_VISIBLE(invisiblePed_, TRUE, FALSE);
        if (invisiblePed_ != c.ped) ENTITY::SET_ENTITY_VISIBLE(c.ped, FALSE, FALSE);
        invisiblePed_ = c.ped;
    }
}

void FeatureManager::revertPlayer(bool /*pedStillValid*/) {
    if (godPed_ && ENTITY::DOES_ENTITY_EXIST(godPed_)) ENTITY::SET_ENTITY_INVINCIBLE(godPed_, FALSE, FALSE);
    godPed_ = 0;
    if (invisiblePed_ && ENTITY::DOES_ENTITY_EXIST(invisiblePed_)) ENTITY::SET_ENTITY_VISIBLE(invisiblePed_, TRUE, FALSE);
    invisiblePed_ = 0;
    if (runSpeedApplied_) PLAYER::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(runSpeedPlayer_, 1.0f);
    runSpeedApplied_ = false;
}

bool FeatureManager::execPlayer(const Command& cmd, const TickContext& c, std::string& msg, bool& handled) {
    switch (cmd.type) {
    case CommandType::HealPlayer: {
        handled = true;
        const int maxHealth = ENTITY::GET_ENTITY_MAX_HEALTH(c.ped);
        if (maxHealth <= 0) {
            msg = "Max health niet leesbaar";
            return false;
        }
        ENTITY::SET_ENTITY_HEALTH(c.ped, maxHealth, 0, 0);
        const int readback = ENTITY::GET_ENTITY_HEALTH(c.ped);
        msg = "Health: " + std::to_string(readback) + "/" + std::to_string(maxHealth);
        return readback == maxHealth;
    }
    case CommandType::GiveParachute: {
        handled = true;
        setToggle(Toggle::AutoParachute, true, &c);
        lastParachuteCheckMs_ = c.nowMs;
        msg = ensureParachute(c.ped)
            ? "Parachute beschikbaar. Automatisch aanvullen staat aan."
            : "Automatisch aanvullen staat aan. De trainer probeert het opnieuw.";
        return true;
    }
    case CommandType::SetArmour: {
        handled = true;
        const int maxArmour = PLAYER::GET_PLAYER_MAX_ARMOUR(c.player);
        const int value = std::clamp(cmd.i[0], 0, std::max(0, maxArmour));
        PED::SET_PED_ARMOUR(c.ped, value);
        const int readback = PED::GET_PED_ARMOUR(c.ped);
        msg = "Armor: " + std::to_string(readback) + "/" + std::to_string(maxArmour);
        return readback == value;
    }
    case CommandType::ClearWanted:
        handled = true;
        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(c.player);
        msg = "Wanted level gewist";
        return PLAYER::GET_PLAYER_WANTED_LEVEL(c.player) == 0;
    case CommandType::SetWanted: {
        handled = true;
        const int level = std::clamp(cmd.i[0], 0, 5);
        if (toggles_[static_cast<int>(Toggle::NeverWanted)] && level > 0) {
            msg = "Zet eerst 'Never wanted' uit";
            return false;
        }
        PLAYER::SET_PLAYER_WANTED_LEVEL(c.player, level, FALSE);
        PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(c.player, FALSE);
        msg = "Wanted level: " + std::to_string(PLAYER::GET_PLAYER_WANTED_LEVEL(c.player));
        return true;
    }
    default:
        return false;
    }
}

} // namespace trainer::features
