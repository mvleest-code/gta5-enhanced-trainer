#include "core/App.hpp"
#include "core/Logger.hpp"
#include "features/FeatureManager.hpp"

#include <algorithm>
#include <nlohmann/json.hpp>

namespace trainer {
namespace {
using nlohmann::json;
constexpr auto kSettingsFile = "settings-profiles.json";
constexpr auto kDefaultProfile = "Standaard";
constexpr std::size_t kMaxProfiles = 100;
}

App::SettingsProfilesView App::settingsProfilesView() const {
    std::lock_guard lock(ioMutex_);
    return settingsProfilesView_;
}

void App::requestSettingsProfile(const std::string& name, bool save) {
    std::lock_guard lock(ioMutex_);
    pendingSettingsProfile_ = SettingsProfileRequest{name, save};
}

void App::loadSettingsProfiles() {
    std::error_code ec;
    const auto path = dataDir_ / kSettingsFile;
    if (!std::filesystem::exists(path, ec)) return;
    const auto text = readTextFile(path);
    const auto data = text ? json::parse(*text, nullptr, false) : json{};
    if (!data.is_object() || !data.contains("profiles") || !data["profiles"].is_object()) {
        settingsProfilesView_.status = "Instellingenprofielen konden niet worden gelezen";
        log::warn("{}", settingsProfilesView_.status);
        return;
    }

    for (const auto& [name, entry] : data["profiles"].items()) {
        if (!hud::isSafeProfileName(name) || !entry.is_object() || !entry.contains("config")) continue;
        const auto parsed = parseConfig(entry["config"].dump());
        if (!parsed.parsedOk) continue;
        SettingsProfile profile;
        profile.config = parsed.config;
        if (const auto flags = entry.find("toggles"); flags != entry.end() && flags->is_array()) {
            for (std::size_t i = 0; i < std::min(flags->size(), profile.toggles.size()); ++i)
                if ((*flags)[i].is_boolean()) profile.toggles[i] = (*flags)[i].get<bool>();
        }
        if (entry.contains("runSpeed") && entry["runSpeed"].is_number())
            profile.runSpeed = std::clamp(entry["runSpeed"].get<float>(), 1.0f, 1.49f);
        if (entry.contains("timeScale") && entry["timeScale"].is_number())
            profile.timeScale = std::clamp(entry["timeScale"].get<float>(), 0.1f, 1.0f);
        if (const auto interval = entry.find("rapidFireIntervalMs");
            interval != entry.end() && interval->is_number_integer()) {
            profile.rapidFireIntervalMs = static_cast<int>(std::clamp(
                interval->get<double>(), double{kMinRapidFireIntervalMs}, double{kMaxRapidFireIntervalMs}));
        }
        settingsProfiles_.emplace(name, std::move(profile));
    }

    if (data.contains("active") && data["active"].is_string()) {
        const auto name = data["active"].get<std::string>();
        if (settingsProfiles_.contains(name)) activeSettingsProfile_ = name;
    }
    if (const auto active = settingsProfiles_.find(activeSettingsProfile_); active != settingsProfiles_.end())
        config_ = active->second.config;
    settingsProfilesView_.active = activeSettingsProfile_;
    for (const auto& [name, profile] : settingsProfiles_)
        if (name != kDefaultProfile) settingsProfilesView_.names.push_back(name);
}

void App::processSettingsProfile(features::FeatureManager& features) {
    std::optional<SettingsProfileRequest> request;
    {
        std::lock_guard lock(ioMutex_);
        request.swap(pendingSettingsProfile_);
    }
    if (!request) return;

    const auto& name = request->name;
    std::string status;
    if (!hud::isSafeProfileName(name)) {
        status = "Gebruik een profielnaam met letters, cijfers, spaties, _ of -";
    } else if (!request->save && !settingsProfiles_.contains(name)) {
        status = "Instellingenprofiel niet gevonden";
    } else if (request->save && settingsProfiles_.size() >= kMaxProfiles && !settingsProfiles_.contains(name)) {
        status = "Maximum aantal instellingenprofielen bereikt";
    } else {
        auto updated = settingsProfiles_;
        if (request->save) {
            GameSnapshot current;
            features.fillSnapshot(current);
            SettingsProfile profile{config(), current.toggles, current.runSpeedMultiplier, current.timeScale,
                                    current.rapidFireIntervalMs};
            updated.insert_or_assign(name, std::move(profile));
        }
        json entries = json::object();
        for (const auto& [key, profile] : updated) {
            entries[key] = {{"config", json::parse(serializeConfig(profile.config))},
                            {"toggles", profile.toggles}, {"runSpeed", profile.runSpeed},
                            {"timeScale", profile.timeScale}, {"rapidFireIntervalMs", profile.rapidFireIntervalMs}};
        }
        const json data = {{"active", name}, {"profiles", std::move(entries)}};
        std::string error;
        if (writeFileAtomic(dataDir_ / kSettingsFile, data.dump(2) + "\n", &error)) {
            settingsProfiles_ = std::move(updated);
            activeSettingsProfile_ = name;
            if (!request->save) {
                const auto& profile = settingsProfiles_.at(name);
                if (config().hud.profile != profile.config.hud.profile) requestProfileLoad(profile.config.hud.profile);
                updateConfig(profile.config);
                features.applySettings(profile.toggles, profile.runSpeed, profile.timeScale,
                                       profile.rapidFireIntervalMs);
            }
            status = request->save ? "Profiel opgeslagen" : "Profiel geladen";
        } else {
            status = "Profiel opslaan mislukt";
            log::error("settings profiles save failed: {}", error);
        }
    }
    std::lock_guard lock(ioMutex_);
    settingsProfilesView_.active = activeSettingsProfile_;
    settingsProfilesView_.status = std::move(status);
    settingsProfilesView_.names = {kDefaultProfile};
    for (const auto& [key, profile] : settingsProfiles_)
        if (key != kDefaultProfile) settingsProfilesView_.names.push_back(key);
}
} // namespace trainer
