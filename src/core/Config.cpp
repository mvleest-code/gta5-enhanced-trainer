#include "core/Config.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <nlohmann/json.hpp>
#include <sstream>

using nlohmann::json;

namespace trainer {
namespace {

struct KeyName { const char* name; int vk; };
constexpr KeyName kKeys[] = {
    {"INSERT", 0x2D}, {"HOME", 0x24}, {"END", 0x23}, {"DELETE", 0x2E}, {"PAGEUP", 0x21}, {"PAGEDOWN", 0x22},
    {"F1", 0x70}, {"F2", 0x71}, {"F3", 0x72}, {"F4", 0x73}, {"F5", 0x74}, {"F6", 0x75},
    {"F7", 0x76}, {"F8", 0x77}, {"F9", 0x78}, {"F10", 0x79}, {"F11", 0x7A}, {"F12", 0x7B},
};

template <class T>
void readField(const json& obj, const char* key, T& out, std::vector<std::string>& warnings, const char* section) {
    if (!obj.is_object() || !obj.contains(key)) return;
    const json& v = obj.at(key);
    try {
        if constexpr (std::is_same_v<T, bool>) {
            if (!v.is_boolean()) throw std::runtime_error("expected boolean");
            out = v.get<bool>();
        } else if constexpr (std::is_same_v<T, std::string>) {
            if (!v.is_string()) throw std::runtime_error("expected string");
            out = v.get<std::string>();
        } else if constexpr (std::is_integral_v<T>) {
            if (!v.is_number_integer()) throw std::runtime_error("expected integer");
            out = v.get<T>();
        } else {
            if (!v.is_number()) throw std::runtime_error("expected number");
            out = v.get<T>();
        }
    } catch (const std::exception& e) {
        warnings.push_back(std::string(section) + "." + key + ": " + e.what() + ", default kept");
    }
}

template <class T>
void clampField(T& v, T lo, T hi, T def, const char* name, std::vector<std::string>& warnings) {
    if (v < lo || v > hi) {
        warnings.push_back(std::string(name) + " out of range, default used");
        v = def;
    }
}

} // namespace

std::optional<int> hotkeyNameToVk(std::string_view name) {
    std::string upper(name);
    std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    for (const auto& k : kKeys)
        if (upper == k.name) return k.vk;
    return std::nullopt;
}

std::vector<std::string> allowedHotkeyNames() {
    std::vector<std::string> out;
    for (const auto& k : kKeys) out.emplace_back(k.name);
    return out;
}

ConfigParseResult parseConfig(std::string_view text) {
    ConfigParseResult r;
    json j = json::parse(text, nullptr, /*allow_exceptions*/ false, /*ignore_comments*/ true);
    if (j.is_discarded() || !j.is_object()) {
        r.warnings.push_back("config is not a valid JSON object, defaults used");
        return r;
    }
    r.parsedOk = true;
    TrainerConfig& c = r.config;
    const TrainerConfig def;

    int schema = 0;
    readField(j, "schemaVersion", schema, r.warnings, "root");
    if (schema > kConfigSchemaVersion)
        r.warnings.push_back("config schemaVersion " + std::to_string(schema) + " is newer than supported; known fields read");
    // Schema migration hook: v0 (missing) -> v1 has identical layout.
    c.schemaVersion = kConfigSchemaVersion;

    if (j.contains("menu")) {
        const json& m = j["menu"];
        readField(m, "toggleKey", c.menu.toggleKey, r.warnings, "menu");
        readField(m, "width", c.menu.width, r.warnings, "menu");
        readField(m, "height", c.menu.height, r.warnings, "menu");
        readField(m, "uiScale", c.menu.uiScale, r.warnings, "menu");
    }
    if (!hotkeyNameToVk(c.menu.toggleKey)) {
        r.warnings.push_back("menu.toggleKey '" + c.menu.toggleKey + "' not allowed, INSERT used");
        c.menu.toggleKey = def.menu.toggleKey;
    }
    clampField(c.menu.width, 400, 4000, def.menu.width, "menu.width", r.warnings);
    clampField(c.menu.height, 300, 3000, def.menu.height, "menu.height", r.warnings);
    clampField(c.menu.uiScale, 0.5f, 3.0f, def.menu.uiScale, "menu.uiScale", r.warnings);

    if (j.contains("hud")) {
        const json& h = j["hud"];
        readField(h, "enabled", c.hud.enabled, r.warnings, "hud");
        readField(h, "crosshair", c.hud.crosshair, r.warnings, "hud");
        readField(h, "profile", c.hud.profile, r.warnings, "hud");
    }
    // Profile names map to files in profiles/: restrict to a safe character set.
    const bool safeName = !c.hud.profile.empty() && c.hud.profile.size() <= 48 &&
        std::all_of(c.hud.profile.begin(), c.hud.profile.end(), [](unsigned char ch) {
            return std::isalnum(ch) || ch == '_' || ch == '-' || ch == ' ';
        });
    if (!safeName) {
        r.warnings.push_back("hud.profile name invalid, 'Default' used");
        c.hud.profile = def.hud.profile;
    }

    if (j.contains("gameplay")) {
        const json& g = j["gameplay"];
        readField(g, "restoreOnDisable", c.gameplay.restoreOnDisable, r.warnings, "gameplay");
        readField(g, "suspendDuringMissions", c.gameplay.suspendDuringMissions, r.warnings, "gameplay");
    }
    if (j.contains("logging")) {
        const json& l = j["logging"];
        readField(l, "level", c.logging.level, r.warnings, "logging");
        readField(l, "maxFileSizeMB", c.logging.maxFileSizeMB, r.warnings, "logging");
        readField(l, "maxFiles", c.logging.maxFiles, r.warnings, "logging");
    }
    static const char* levels[] = {"debug", "info", "warn", "error", "off"};
    if (std::none_of(std::begin(levels), std::end(levels), [&](const char* l) { return c.logging.level == l; })) {
        r.warnings.push_back("logging.level invalid, 'info' used");
        c.logging.level = def.logging.level;
    }
    clampField(c.logging.maxFileSizeMB, 1, 100, def.logging.maxFileSizeMB, "logging.maxFileSizeMB", r.warnings);
    clampField(c.logging.maxFiles, 1, 20, def.logging.maxFiles, "logging.maxFiles", r.warnings);
    return r;
}

std::string serializeConfig(const TrainerConfig& c) {
    json j = {
        {"schemaVersion", kConfigSchemaVersion},
        {"menu", {{"toggleKey", c.menu.toggleKey}, {"width", c.menu.width}, {"height", c.menu.height}, {"uiScale", c.menu.uiScale}}},
        {"hud", {{"enabled", c.hud.enabled}, {"crosshair", c.hud.crosshair}, {"profile", c.hud.profile}}},
        {"gameplay", {{"restoreOnDisable", c.gameplay.restoreOnDisable}, {"suspendDuringMissions", c.gameplay.suspendDuringMissions}}},
        {"logging", {{"level", c.logging.level}, {"maxFileSizeMB", c.logging.maxFileSizeMB}, {"maxFiles", c.logging.maxFiles}}},
    };
    return j.dump(2) + "\n";
}

std::optional<std::string> readTextFile(const std::filesystem::path& path, std::uintmax_t maxBytes) {
    std::error_code ec;
    const auto size = std::filesystem::file_size(path, ec);
    if (ec || size > maxBytes) return std::nullopt;
    std::ifstream in(path, std::ios::binary);
    if (!in) return std::nullopt;
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

bool writeFileAtomic(const std::filesystem::path& path, std::string_view content, std::string* error) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    fs::path tmp = path;
    tmp += ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) {
            if (error) *error = "cannot open " + tmp.string();
            return false;
        }
        out.write(content.data(), static_cast<std::streamsize>(content.size()));
        out.flush();
        if (!out) {
            if (error) *error = "write failed for " + tmp.string();
            return false;
        }
    }
    fs::rename(tmp, path, ec); // MSVC: MoveFileExW(MOVEFILE_REPLACE_EXISTING)
    if (ec) {
        if (error) *error = "rename failed: " + ec.message();
        fs::remove(tmp, ec);
        return false;
    }
    return true;
}

ConfigParseResult loadConfigFile(const std::filesystem::path& path) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!fs::exists(path, ec)) {
        ConfigParseResult r;
        r.parsedOk = true;
        r.warnings.push_back("config.json not found, defaults written");
        saveConfigFile(path, r.config);
        return r;
    }
    auto text = readTextFile(path);
    ConfigParseResult r = text ? parseConfig(*text) : ConfigParseResult{};
    if (!text) r.warnings.push_back("config.json unreadable or larger than 1 MiB, defaults used");
    if (!r.parsedOk) {
        const auto stamp = std::chrono::duration_cast<std::chrono::seconds>(
                               std::chrono::system_clock::now().time_since_epoch()).count();
        fs::path backup = path;
        backup += ".corrupt-" + std::to_string(stamp);
        fs::copy_file(path, backup, fs::copy_options::overwrite_existing, ec);
        r.warnings.push_back("original preserved as " + backup.filename().string());
    }
    return r;
}

bool saveConfigFile(const std::filesystem::path& path, const TrainerConfig& config, std::string* error) {
    return writeFileAtomic(path, serializeConfig(config), error);
}

} // namespace trainer
