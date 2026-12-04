#include "core/Logger.hpp"
#include "core/MoneyMath.hpp"
#include "features/FeatureManager.hpp"
#include "game/Characters.hpp"
#include "game/Natives.generated.hpp"

#include <format>

namespace trainer::features {

using namespace native;

// Single-player cash lives in the SPx_TOTAL_CASH stats (candidate mapping, see
// docs/NATIVE_MAP.md). Only the *active* story character is edited, identified
// by its ped model; custom peds and switches are rejected.
bool FeatureManager::execMoney(const Command& cmd, const TickContext& c, std::string& msg, bool& handled) {
    if (cmd.type != CommandType::Money) return false;
    handled = true;

    const Character modelChar = characters::fromModelHash(ENTITY::GET_ENTITY_MODEL(c.ped));
    if (modelChar == Character::Unknown || modelChar != c.character) {
        msg = "Geen (bekend) story-personage actief";
        return false;
    }
    const auto stat = characters::cashStatHash(modelChar);
    if (!stat) {
        msg = "Geen cash-stat voor personage";
        return false;
    }

    int current = 0;
    if (!STATS::STAT_GET_INT(*stat, &current, -1)) {
        msg = "Saldo niet leesbaar (STAT_GET_INT faalde)";
        return false;
    }
    const auto r = money::apply(cmd.moneyOp, current, cmd.amount);
    if (!r.ok()) {
        msg = std::string(money::errorText(r.error));
        return false;
    }
    if (!STATS::STAT_SET_INT(*stat, static_cast<int>(r.newBalance), TRUE)) {
        msg = "STAT_SET_INT faalde";
        return false;
    }
    int readback = 0;
    const bool readOk = STATS::STAT_GET_INT(*stat, &readback, -1);
    log::info("money {} {}: {} -> {} (readback {})", characterName(modelChar), characters::cashStatName(modelChar),
              current, r.newBalance, readOk ? std::to_string(readback) : "n/a");
    if (!readOk || readback != r.newBalance) {
        msg = std::format("Readback wijkt af: verwacht ${}, gelezen {}", r.newBalance, readOk ? std::to_string(readback) : "n/a");
        return false;
    }
    msg = std::format("{}: ${} -> ${}", characterName(modelChar), current, readback);
    return true;
}

} // namespace trainer::features
