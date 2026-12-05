#include "core/App.hpp"

#include "core/Catalog.hpp"
#include "core/Logger.hpp"
#include "features/FeatureManager.hpp"
#include "game/Compatibility.hpp"
#include "game/GameBridge.hpp"
#include "game/SessionGuard.hpp"
#include "game/ShvApi.hpp"
#include "hud/widgets/Widgets.hpp"
#include "input/InputManager.hpp"
#include "render/Dx12Renderer.hpp"

#include <algorithm>

namespace trainer {

namespace {
constexpr std::uint32_t kFastSnapshotMs = 33;   // ~30 Hz
constexpr std::uint32_t kSlowSnapshotMs = 300;  // ~3 Hz
constexpr std::uint32_t kConfigSaveDebounceMs = 1000;

std::uint32_t tickMs() { return static_cast<std::uint32_t>(GetTickCount64()); }
} // namespace

App& App::get() {
    static App app;
    return app;
}

void App::attach(HMODULE module) { module_ = module; }

void App::detach(bool processTerminating) {
    if (processTerminating) return; // process is going away: don't touch other threads/GPU
    // Hot unload (FreeLibrary) is not an MVP feature; do the minimum safe cleanup.
    input::uninstall();
    render::uninstall();
    log::shutdown();
}

void App::setMenuOpen(bool open) {
    if (menuOpen_.exchange(open) != open) {
        log::debug("menu {}", open ? "opened" : "closed");
        if (!open) hudEditMode_ = false;
    }
}

TrainerConfig App::config() const {
    std::lock_guard lock(configMutex_);
    return config_;
}

bool App::hudOverlayEnabled() const {
    std::lock_guard lock(configMutex_);
    return config_.hud.enabled || config_.hud.crosshair;
}

void App::updateConfig(const TrainerConfig& c) {
    std::lock_guard lock(configMutex_);
    config_ = c;
    configDirty_ = true;
    configDirtySinceMs_ = tickMs();
}

void App::requestProfileSave(const hud::HudProfile& p) {
    std::lock_guard lock(ioMutex_);
    pendingSave_ = p;
}
void App::requestProfileLoad(const std::string& name) {
    std::lock_guard lock(ioMutex_);
    pendingLoad_ = name;
}
void App::requestProfileDelete(const std::string& name) {
    std::lock_guard lock(ioMutex_);
    pendingDelete_ = name;
}
std::optional<hud::HudProfile> App::takeLoadedProfile() {
    std::lock_guard lock(ioMutex_);
    auto p = std::move(loadedProfile_);
    loadedProfile_.reset();
    return p;
}
std::vector<std::string> App::profileNames() const {
    std::lock_guard lock(ioMutex_);
    return profileNames_;
}
std::string App::profileIoStatus() const {
    std::lock_guard lock(ioMutex_);
    return profileIoStatus_;
}

RendererStatus App::rendererStatus() const {
    std::lock_guard lock(rendererMutex_);
    return renderer_;
}
void App::updateRendererStatus(const std::function<void(RendererStatus&)>& fn) {
    std::lock_guard lock(rendererMutex_);
    fn(renderer_);
}

std::string App::buildSummary() const {
    std::lock_guard lock(configMutex_);
    return buildSummary_;
}

std::filesystem::path App::profilePath(const std::string& name) const { return dataDir_ / "profiles" / (name + ".json"); }

void App::refreshProfileList() {
    std::vector<std::string> names;
    std::error_code ec;
    for (const auto& e : std::filesystem::directory_iterator(dataDir_ / "profiles", ec)) {
        if (!e.is_regular_file() || e.path().extension() != ".json") continue;
        const std::string stem = e.path().stem().string();
        if (hud::isSafeProfileName(stem)) names.push_back(stem);
    }
    std::sort(names.begin(), names.end());
    std::lock_guard lock(ioMutex_);
    profileNames_ = std::move(names);
}

void App::processIo() {
    std::optional<hud::HudProfile> save;
    std::optional<std::string> load, del;
    {
        std::lock_guard lock(ioMutex_);
        save = std::move(pendingSave_);
        load = std::move(pendingLoad_);
        del = std::move(pendingDelete_);
        pendingSave_.reset();
        pendingLoad_.reset();
        pendingDelete_.reset();
    }
    std::string status;
    if (save) {
        if (!hud::isSafeProfileName(save->name)) {
            status = "Ongeldige profielnaam";
        } else {
            std::string err;
            status = writeFileAtomic(profilePath(save->name), hud::serializeProfile(*save), &err)
                         ? "Profiel '" + save->name + "' opgeslagen"
                         : "Opslaan mislukt: " + err;
            log::info("{}", status);
        }
    }
    if (del && hud::isSafeProfileName(*del) && *del != "Default") {
        std::error_code ec;
        std::filesystem::remove(profilePath(*del), ec);
        status = ec ? "Verwijderen mislukt" : "Profiel '" + *del + "' verwijderd";
    }
    if (load) {
        if (!hud::isSafeProfileName(*load)) {
            status = "Ongeldige profielnaam";
        } else if (auto text = readTextFile(profilePath(*load), hud::kMaxProfileBytes)) {
            auto r = hud::parseProfile(*text, hud::knownWidgetIds());
            for (const auto& w : r.warnings) log::warn("profile {}: {}", *load, w);
            if (r.parsedOk) {
                r.profile.name = *load;
                std::lock_guard lock(ioMutex_);
                loadedProfile_ = std::move(r.profile);
                status = "Profiel '" + *load + "' geladen" + (r.warnings.empty() ? "" : " (met waarschuwingen, zie log)");
            } else {
                status = "Profiel '" + *load + "' is corrupt; niet geladen";
            }
        } else {
            status = "Profiel '" + *load + "' niet gevonden of te groot";
        }
    }
    if (save || load || del) {
        refreshProfileList();
        std::lock_guard lock(ioMutex_);
        profileIoStatus_ = status;
    }

    bool saveConfig = false;
    TrainerConfig cfg;
    {
        std::lock_guard lock(configMutex_);
        if (configDirty_ && tickMs() - configDirtySinceMs_ >= kConfigSaveDebounceMs) {
            saveConfig = true;
            configDirty_ = false;
            cfg = config_;
        }
    }
    if (saveConfig) {
        std::string err;
        if (!saveConfigFile(dataDir_ / "config.json", cfg, &err)) log::error("config save failed: {}", err);
        log::setLevel(log::parseLevel(cfg.logging.level));
    }
}

void App::initOnScriptThread() {
    if (initialized_) return;
    initialized_ = true;

    wchar_t buf[MAX_PATH * 2] = {};
    GetModuleFileNameW(module_, buf, static_cast<DWORD>(std::size(buf)));
    dataDir_ = std::filesystem::path(buf).parent_path() / "CustomTrainer";
    std::error_code ec;
    std::filesystem::create_directories(dataDir_ / "profiles", ec);
    std::filesystem::create_directories(dataDir_ / "logs", ec);

    auto cfg = loadConfigFile(dataDir_ / "config.json");
    log::Options lo;
    lo.directory = dataDir_ / "logs";
    lo.level = log::parseLevel(cfg.config.logging.level);
    lo.maxFileSizeBytes = static_cast<std::uint64_t>(cfg.config.logging.maxFileSizeMB) * 1024 * 1024;
    lo.maxFiles = cfg.config.logging.maxFiles;
    log::init(lo);
    log::info("==== CustomTrainer {} starting ====", TRAINER_VERSION);
    for (const auto& w : cfg.warnings) log::warn("config: {}", w);
    {
        std::lock_guard lock(configMutex_);
        config_ = cfg.config;
    }

    // Default HUD profile: shipped file if present, otherwise the built-in default.
    if (!std::filesystem::exists(profilePath("Default"), ec))
        writeFileAtomic(profilePath("Default"), hud::serializeProfile(hud::defaultProfile()));
    refreshProfileList();
    loadSettingsProfiles();
    settingsProfiles_.try_emplace("Standaard", SettingsProfile{config()});
    log::setLevel(log::parseLevel(config().logging.level));
    requestProfileLoad(config().hud.profile);
}

void App::scriptMain() {
    initOnScriptThread();

    const BuildInfo build = detectBuild();
    {
        std::lock_guard lock(configMutex_);
        buildSummary_ = build.summary();
    }
    log::info("game build: {}", build.summary());
    if (!build.isEnhanced) log::error("not GTA5_Enhanced.exe - trainer stays disabled");
    else if (build.shvGameVersion == kShvVersionUnknown) log::error("Script Hook V reports an unknown game version - trainer stays disabled");

    SessionGuard guard;
    features::FeatureManager features;
    if (const auto it = settingsProfiles_.find(activeSettingsProfile_); it != settingsProfiles_.end())
        features.applySettings(it->second.toggles, it->second.runSpeed, it->second.timeScale,
                               it->second.rapidFireIntervalMs);
    features::TickContext ctx;
    GameSnapshot snap;
    std::vector<float> vehicleTopSpeeds;
    std::uint64_t generation = 0;
    std::uint32_t lastFast = 0, lastSlow = 0;
    bool rendererInstallTried = false;
    SessionState lastState = SessionState::NotReady;
    bool missionPaused = false;
    bool wasShowingOverlay = false;

    for (;;) {
        const SessionProbe probe = bridge::probeSession(build.supported);
        const bool sessionChanged = guard.update(probe);
        if (sessionChanged) {
            log::info("session: {} ({})", sessionStateName(guard.state()), guard.reason());
            if (guard.multiplayerDetected()) log::warn("multiplayer signal detected - all features blocked");
        }
        const bool ready = guard.allowsGameplay();
        if (lastState == SessionState::StoryReady && !ready) {
            features.suspend(commands_, guard.reason().c_str());
            setMenuOpen(false); // release input on suspend
        }
        lastState = guard.state();

        if (ready && !rendererInstallTried) {
            rendererInstallTried = true;
            render::install();
        }

        const TrainerConfig cfg = config();
        bool ctxOk = ready && bridge::buildTickContext(ctx);
        const bool blockForMission = ctxOk && cfg.gameplay.suspendDuringMissions && ctx.onMission;
        if (blockForMission != missionPaused) {
            missionPaused = blockForMission;
            log::info("mission {} - trainer gameplay {}", blockForMission ? "active" : "ended",
                      blockForMission ? "paused (setting suspendDuringMissions)" : "resumed");
            if (blockForMission) features.suspend(commands_, "missie actief");
        }
        commands_.setAccepting(ctxOk && !blockForMission,
                               blockForMission ? "geblokkeerd tijdens missie (instelling)" : guard.reason().c_str());

        if (ctxOk && menuOpen()) bridge::disableGameControls();

        if (ctxOk && !blockForMission) {
            features.tick(ctx, commands_, menuOpen());
            for (const Command& cmd : commands_.drain(8)) {
                // Re-validate right before each write.
                if (!bridge::buildTickContext(ctx)) {
                    ctxOk = false;
                    commands_.complete(cmd.id, false, "Speler niet geldig");
                    continue;
                }
                features.execute(cmd, ctx, commands_);
            }
        }
        if (ctxOk && commands_.size() == 0) processSettingsProfile(features);

        const std::uint32_t now = tickMs();
        const bool showingOverlay = menuOpen() || cfg.hud.enabled;
        const bool openingOverlay = showingOverlay && !wasShowingOverlay;
        if (sessionChanged || openingOverlay ||
            ((showingOverlay || cfg.hud.crosshair) && now - lastFast >= kFastSnapshotMs)) {
            const bool slow = openingOverlay || now - lastSlow >= kSlowSnapshotMs;
            snap.generation = ++generation;
            snap.gameTimerMs = probe.nowMs;
            snap.session = guard.state();
            snap.sessionReason = blockForMission ? "missie actief (gepauzeerd)" : guard.reason();
            if (showingOverlay || cfg.hud.crosshair) bridge::fillDisplayFlags(snap);
            snap.holdingWeapon = cfg.hud.crosshair && ctxOk && bridge::isHoldingWeapon(ctx);
            if (showingOverlay) {
                if (ctxOk) {
                    bridge::fillSnapshot(snap, ctx, slow);
                    if (menuOpen() && !snap.vehicleTopSpeeds) {
                        bridge::readVehicleTopSpeeds(vehicleTopSpeeds);
                        if (vehicleTopSpeeds.size() == catalog::vehicles().size())
                            snap.vehicleTopSpeeds = std::make_shared<const std::vector<float>>(std::move(vehicleTopSpeeds));
                    }
                } else {
                    snap.health.reset(); snap.maxHealth.reset(); snap.armour.reset(); snap.speedMs.reset();
                    snap.vehicle.reset(); snap.weapon.reset(); snap.position.reset(); snap.inVehicle = false;
                }
                features.fillSnapshot(snap);
                if (slow) lastSlow = now;
            }
            lastFast = now;
            snapshot_.store(std::make_shared<const GameSnapshot>(snap));
        }
        wasShowingOverlay = showingOverlay;

        processIo(); // cheap unless a save/load was requested
        scriptWait(0);
    }
}

} // namespace trainer
