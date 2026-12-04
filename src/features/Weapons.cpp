#include "core/Catalog.hpp"
#include "core/Joaat.hpp"
#include "core/Logger.hpp"
#include "features/FeatureManager.hpp"
#include "game/Natives.generated.hpp"

#include <algorithm>

namespace trainer::features {

using namespace native;

namespace {
constexpr int kGiveAmmo = 250;
constexpr int kRefillAmmo = 9999; // the game clamps to the weapon's maximum
constexpr Hash kUnarmed = joaat("WEAPON_UNARMED");
} // namespace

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
        msg = cmd.text + " gegeven";
        return true;
    }
    case CommandType::GiveAllWeapons: {
        handled = true;
        int given = 0;
        for (const auto& w : catalog::weapons()) {
            const Hash h = joaat(w.name);
            if (!WEAPON::IS_WEAPON_VALID(h)) continue;
            WEAPON::GIVE_WEAPON_TO_PED(c.ped, h, kGiveAmmo, FALSE, FALSE);
            ++given;
        }
        msg = std::to_string(given) + " wapens gegeven";
        return given > 0;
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
