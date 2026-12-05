#include "core/Catalog.hpp"
#include "core/Joaat.hpp"
#include "core/Logger.hpp"
#include "features/FeatureManager.hpp"
#include "game/Natives.generated.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

namespace trainer::features {

using namespace native;

namespace {
constexpr int kGiveAmmo = 250;
constexpr int kRefillAmmo = 9999; // the game clamps to the weapon's maximum
constexpr Hash kUnarmed = joaat("WEAPON_UNARMED");
constexpr int kPlayerControl = 0;
constexpr int kAttack = 24;
constexpr int kWeaponWheel = 37;

bool fitComponent(Ped ped, const catalog::WeaponUpgrade& upgrade) {
    if (!WEAPON::DOES_WEAPON_TAKE_WEAPON_COMPONENT(upgrade.weapon, upgrade.component)) return false;
    if (!WEAPON::HAS_PED_GOT_WEAPON_COMPONENT(ped, upgrade.weapon, upgrade.component))
        WEAPON::GIVE_WEAPON_COMPONENT_TO_PED(ped, upgrade.weapon, upgrade.component);
    return WEAPON::HAS_PED_GOT_WEAPON_COMPONENT(ped, upgrade.weapon, upgrade.component);
}

int fitUpgrades(Ped ped, Hash weapon) {
    const auto upgrades = catalog::weaponUpgrades(weapon);
    std::vector<std::string_view> fittedSlots;
    // Prefer larger magazines and advanced optics, then the first compatible upgrade per slot.
    for (int priority : {0, 1}) {
        for (const auto& upgrade : upgrades) {
            if (upgrade.autoPriority != priority ||
                std::find(fittedSlots.begin(), fittedSlots.end(), upgrade.slot) != fittedSlots.end()) continue;
            if (fitComponent(ped, upgrade)) fittedSlots.push_back(upgrade.slot);
        }
    }
    return static_cast<int>(fittedSlots.size());
}
} // namespace

void FeatureManager::tickRapidFire(const TickContext& c, bool menuOpen) {
    if (!toggle(Toggle::RapidFire) || menuOpen || c.vehicle ||
        HUD::IS_PAUSE_MENU_ACTIVE() || CUTSCENE::IS_CUTSCENE_PLAYING() ||
        PAD::IS_DISABLED_CONTROL_PRESSED(kPlayerControl, kWeaponWheel) ||
        !PAD::IS_DISABLED_CONTROL_PRESSED(kPlayerControl, kAttack)) {
        lastRapidShotMs_.reset();
        return;
    }

    Hash weapon = 0;
    if (!WEAPON::GET_CURRENT_PED_WEAPON(c.ped, &weapon, TRUE) ||
        weapon == 0 || weapon == kUnarmed) {
        lastRapidShotMs_.reset();
        return;
    }

    // Only conventional firearms use scripted fire. Let GTA handle launchers,
    // throwables, melee weapons and specialized weapons.
    switch (WEAPON::GET_WEAPONTYPE_GROUP(weapon)) {
    case joaat("GROUP_PISTOL"):
    case joaat("GROUP_SMG"):
    case joaat("GROUP_RIFLE"):
    case joaat("GROUP_MG"):
    case joaat("GROUP_SHOTGUN"):
    case joaat("GROUP_SNIPER"):
        break;
    default:
        lastRapidShotMs_.reset();
        return;
    }

    const Entity weaponEntity = WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX(c.ped, TRUE);
    if (!weaponEntity || !ENTITY::DOES_ENTITY_EXIST(weaponEntity) ||
        !WEAPON::HAS_WEAPON_ASSET_LOADED(weapon)) {
        lastRapidShotMs_.reset();
        return;
    }
    const float damage = WEAPON::GET_WEAPON_DAMAGE(weapon, 0);
    if (!std::isfinite(damage) || damage <= 0.0f) return;

    // Scripted shots replace normal attack input, so animation and native fire
    // cooldown cannot delay the next shot.
    PAD::DISABLE_CONTROL_ACTION(kPlayerControl, kAttack, TRUE);
    if (PED::IS_PED_RELOADING(c.ped)) {
        lastRapidShotMs_.reset();
        return;
    }

    int clipAmmo = 0;
    if (!WEAPON::GET_AMMO_IN_CLIP(c.ped, weapon, &clipAmmo)) return;
    if (clipAmmo <= 0) {
        if (WEAPON::GET_AMMO_IN_PED_WEAPON(c.ped, weapon) > 0) WEAPON::MAKE_PED_RELOAD(c.ped);
        return;
    }
    if (lastRapidShotMs_ && c.nowMs - *lastRapidShotMs_ < static_cast<std::uint32_t>(rapidFireIntervalMs_)) {
        return;
    }

    const int muzzle = ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME(weaponEntity, "gun_muzzle");
    const Vector3 origin = muzzle >= 0
        ? ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE(weaponEntity, muzzle)
        : ENTITY::GET_ENTITY_COORDS(weaponEntity, TRUE);
    const Vector3 camera = CAMERA::GET_GAMEPLAY_CAM_COORD();
    const Vector3 rotation = CAMERA::GET_GAMEPLAY_CAM_ROT(2);
    constexpr float radians = std::numbers::pi_v<float> / 180.0f;
    constexpr float range = 250.0f;
    const float pitch = rotation.x * radians;
    const float yaw = rotation.z * radians;
    const float horizontal = std::cos(pitch);
    const Vector3 target{
        camera.x - std::sin(yaw) * horizontal * range,
        camera.y + std::cos(yaw) * horizontal * range,
        camera.z + std::sin(pitch) * range
    };

    if (!toggle(Toggle::NoReload) && !WEAPON::SET_AMMO_IN_CLIP(c.ped, weapon, clipAmmo - 1)) return;

    MISC::SHOOT_SINGLE_BULLET_BETWEEN_COORDS(
        origin.x, origin.y, origin.z, target.x, target.y, target.z,
        std::max(1, static_cast<int>(damage)), TRUE, weapon, c.ped, TRUE, FALSE, -1.0f);
    lastRapidShotMs_ = c.nowMs;
}

void FeatureManager::tickWeapons(const TickContext& c) {
    if (toggles_[static_cast<int>(Toggle::NoReload)] && noReloadPed_ != c.ped) {
        if (noReloadPed_ && ENTITY::DOES_ENTITY_EXIST(noReloadPed_)) WEAPON::SET_PED_INFINITE_AMMO_CLIP(noReloadPed_, FALSE);
        WEAPON::SET_PED_INFINITE_AMMO_CLIP(c.ped, TRUE);
        noReloadPed_ = c.ped;
    }
    if (toggles_[static_cast<int>(Toggle::InfiniteAmmo)]) {
        if (infiniteAmmoPed_ != c.ped) {
            revertWeapons();
            if (toggles_[static_cast<int>(Toggle::NoReload)]) { // revertWeapons cleared it; re-apply
                WEAPON::SET_PED_INFINITE_AMMO_CLIP(c.ped, TRUE);
                noReloadPed_ = c.ped;
            }
            infiniteAmmoPed_ = c.ped;
        }
        const Hash w = WEAPON::GET_SELECTED_PED_WEAPON(c.ped);
        if (w && w != kUnarmed &&
            std::find(infiniteAmmoWeapons_.begin(), infiniteAmmoWeapons_.end(), w) == infiniteAmmoWeapons_.end()) {
            WEAPON::SET_PED_INFINITE_AMMO(c.ped, TRUE, w);
            infiniteAmmoWeapons_.push_back(w);
        }
    }
}

void FeatureManager::revertWeapons() {
    const bool pedOk = infiniteAmmoPed_ && ENTITY::DOES_ENTITY_EXIST(infiniteAmmoPed_);
    if (pedOk && !toggles_[static_cast<int>(Toggle::InfiniteAmmo)])
        for (Hash w : infiniteAmmoWeapons_) WEAPON::SET_PED_INFINITE_AMMO(infiniteAmmoPed_, FALSE, w);
    if (!toggles_[static_cast<int>(Toggle::InfiniteAmmo)] || !pedOk) {
        infiniteAmmoWeapons_.clear();
        infiniteAmmoPed_ = 0;
    }
    if (noReloadPed_ && !toggles_[static_cast<int>(Toggle::NoReload)]) {
        if (ENTITY::DOES_ENTITY_EXIST(noReloadPed_)) WEAPON::SET_PED_INFINITE_AMMO_CLIP(noReloadPed_, FALSE);
        noReloadPed_ = 0;
    }
}

bool FeatureManager::execWeapons(const Command& cmd, const TickContext& c, std::string& msg, bool& handled) {
    switch (cmd.type) {
    case CommandType::GiveWeapon: {
        handled = true;
        const Hash h = joaat(cmd.text);
        if (cmd.text.empty() || !WEAPON::IS_WEAPON_VALID(h)) {
            msg = "Ongeldig wapen: " + cmd.text;
            return false;
        }
        WEAPON::GIVE_WEAPON_TO_PED(c.ped, h, kGiveAmmo, FALSE, TRUE);
        if (!WEAPON::HAS_PED_GOT_WEAPON(c.ped, h, FALSE)) {
            msg = "Wapen geven mislukt: " + cmd.text;
            return false;
        }
        msg = cmd.text + " gegeven";
        if (cmd.flag) msg += " | upgrades actief: " + std::to_string(fitUpgrades(c.ped, h));
        return true;
    }
    case CommandType::GiveAllWeapons: {
        handled = true;
        int given = 0;
        int fitted = 0;
        for (const auto& w : catalog::weapons()) {
            const Hash h = joaat(w.name);
            if (!WEAPON::IS_WEAPON_VALID(h)) continue;
            WEAPON::GIVE_WEAPON_TO_PED(c.ped, h, kGiveAmmo, FALSE, FALSE);
            if (!WEAPON::HAS_PED_GOT_WEAPON(c.ped, h, FALSE)) continue;
            ++given;
            if (cmd.flag) fitted += fitUpgrades(c.ped, h);
        }
        msg = std::to_string(given) + " / " + std::to_string(catalog::weapons().size()) + " in bezit";
        if (cmd.flag) msg += " | upgrades actief: " + std::to_string(fitted);
        return given > 0;
    }
    case CommandType::UpgradeOwnedWeapons: {
        handled = true;
        Hash previous = 0;
        int fitted = 0;
        for (const auto& upgrade : catalog::weaponUpgrades()) {
            if (upgrade.weapon == previous) continue;
            previous = upgrade.weapon;
            if (WEAPON::IS_WEAPON_VALID(previous) && WEAPON::HAS_PED_GOT_WEAPON(c.ped, previous, FALSE))
                fitted += fitUpgrades(c.ped, previous);
        }
        msg = fitted > 0 ? "Upgrades actief: " + std::to_string(fitted) : "Geen passende upgrades gevonden";
        return fitted > 0;
    }
    case CommandType::FitWeaponComponent:
    case CommandType::SetWeaponTint: {
        handled = true;
        const Hash weapon = cmd.weaponHash;
        if (!weapon || WEAPON::GET_SELECTED_PED_WEAPON(c.ped) != weapon ||
            !WEAPON::HAS_PED_GOT_WEAPON(c.ped, weapon, FALSE)) {
            msg = "Wapen niet meer in hand";
            return false;
        }
        const int index = cmd.i[0];
        if (cmd.type == CommandType::FitWeaponComponent) {
            const auto upgrades = catalog::weaponUpgrades(weapon);
            if (index < 0 || static_cast<std::size_t>(index) >= upgrades.size() ||
                !fitComponent(c.ped, upgrades[index])) {
                msg = "Onderdeel niet beschikbaar voor dit wapen";
                return false;
            }
            msg = std::string(upgrades[index].label) + " actief";
            return true;
        }
        if (index < 0 || index >= WEAPON::GET_WEAPON_TINT_COUNT(weapon)) {
            msg = "Kleur niet beschikbaar voor dit wapen";
            return false;
        }
        WEAPON::SET_PED_WEAPON_TINT_INDEX(c.ped, weapon, index);
        const bool applied = WEAPON::GET_PED_WEAPON_TINT_INDEX(c.ped, weapon) == index;
        msg = applied ? "Wapenkleur aangepast" : "Wapenkleur aanpassen mislukt";
        return applied;
    }
    case CommandType::RefillAmmo: {
        handled = true;
        const Hash w = WEAPON::GET_SELECTED_PED_WEAPON(c.ped);
        if (!w || w == kUnarmed) {
            msg = "Geen wapen in hand";
            return false;
        }
        WEAPON::SET_PED_AMMO(c.ped, w, kRefillAmmo, FALSE);
        msg = "Ammo: " + std::to_string(WEAPON::GET_AMMO_IN_PED_WEAPON(c.ped, w));
        return true;
    }
    default:
        return false;
    }
}

} // namespace trainer::features
