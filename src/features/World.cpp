#include "core/Catalog.hpp"
#include "core/Logger.hpp"
#include "features/FeatureManager.hpp"
#include "game/Natives.generated.hpp"

#include <format>

namespace trainer::features {

using namespace native;

void FeatureManager::tickWorld(const TickContext&) {
    if (toggles_[static_cast<int>(Toggle::FreezeClock)] && !clockPaused_) {
        CLOCK::PAUSE_CLOCK(TRUE);
        clockPaused_ = true;
    }
    if (toggles_[static_cast<int>(Toggle::SlowMotion)]) {
        MISC::SET_TIME_SCALE(timeScale_); // re-asserted each tick: cutscenes/missions may change it
        timeScaleApplied_ = true;
    }
}

void FeatureManager::revertWorld() {
    if (clockPaused_ && !toggles_[static_cast<int>(Toggle::FreezeClock)]) {
        CLOCK::PAUSE_CLOCK(FALSE);
        clockPaused_ = false;
    } else if (clockPaused_) {
        // suspend: unpause now, re-applied on resume
        CLOCK::PAUSE_CLOCK(FALSE);
        clockPaused_ = false;
    }
    if (timeScaleApplied_) {
        MISC::SET_TIME_SCALE(1.0f);
        timeScaleApplied_ = false;
    }
}

bool FeatureManager::execWorld(const Command& cmd, std::string& msg, bool& handled) {
    switch (cmd.type) {
    case CommandType::SetClock: {
        handled = true;
        const int h = cmd.i[0], m = cmd.i[1];
        if (h < 0 || h > 23 || m < 0 || m > 59) {
            msg = "Ongeldige tijd";
            return false;
        }
        CLOCK::SET_CLOCK_TIME(h, m, 0);
        msg = std::format("Tijd: {:02}:{:02}", CLOCK::GET_CLOCK_HOURS(), CLOCK::GET_CLOCK_MINUTES());
        return CLOCK::GET_CLOCK_HOURS() == h;
    }
    case CommandType::SetWeather:
        handled = true;
        if (!catalog::isKnownWeatherName(cmd.text)) {
            msg = "Onbekend weertype";
            return false;
        }
        MISC::SET_WEATHER_TYPE_NOW_PERSIST(cmd.text.c_str());
        msg = "Weer: " + cmd.text;
        return true;
    case CommandType::ClearWeather:
        handled = true;
        MISC::CLEAR_WEATHER_TYPE_PERSIST();
        msg = "Weer weer dynamisch";
        return true;
    default:
        return false;
    }
}

} // namespace trainer::features
