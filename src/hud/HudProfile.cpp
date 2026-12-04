#include "hud/HudProfile.hpp"

#include <algorithm>
#include <cmath>
#include <nlohmann/json.hpp>

using nlohmann::json;

namespace trainer::hud {

std::string_view visibilityName(Visibility v) {
    switch (v) {
    case Visibility::Always: return "always";
    case Visibility::InVehicle: return "in_vehicle";
    case Visibility::OnFoot: return "on_foot";
    }
    return "always";
}

WidgetConfig* HudProfile::find(std::string_view id) {
    for (auto& w : widgets)
        if (w.id == id) return &w;
    return nullptr;
}
const WidgetConfig* HudProfile::find(std::string_view id) const {
    for (const auto& w : widgets)
        if (w.id == id) return &w;
    return nullptr;
}

bool isSafeProfileName(std::string_view n) {
    return !n.empty() && n.size() <= 48 && std::all_of(n.begin(), n.end(), [](unsigned char c) {
        return std::isalnum(c) || c == '_' || c == '-' || c == ' ';
    });
}

namespace {

float finiteOr(const json& v, float def) {
    if (!v.is_number()) return def;
    const double d = v.get<double>();
    return std::isfinite(d) ? static_cast<float>(d) : def;
}

std::uint32_t parseColor(const json& v, std::uint32_t def) {
    // "#RRGGBBAA" or "#RRGGBB"
    if (!v.is_string()) return def;
    const std::string s = v.get<std::string>();
    if ((s.size() != 7 && s.size() != 9) || s[0] != '#') return def;
    std::uint32_t value = 0;
    for (std::size_t i = 1; i < s.size(); ++i) {
        const char c = s[i];
        int d = (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : -1;
        if (d < 0) return def;
        value = (value << 4) | static_cast<std::uint32_t>(d);
    }
    if (s.size() == 7) value = (value << 8) | 0xFF;
    return value;
}

std::string colorString(std::uint32_t c) {
    char buf[10];
    std::snprintf(buf, sizeof(buf), "#%08X", c);
    return buf;
}

} // namespace

ProfileParseResult parseProfile(std::string_view text, const std::set<std::string, std::less<>>& known) {
    ProfileParseResult r;
    if (text.size() > kMaxProfileBytes) {
        r.warnings.push_back("profile larger than 256 KiB, ignored");
        return r;
    }
    json j = json::parse(text, nullptr, false, true);
    if (j.is_discarded() || !j.is_object()) {
        r.warnings.push_back("profile is not a valid JSON object");
        return r;
    }
    r.parsedOk = true;
    HudProfile& p = r.profile;

    const int schema = j.value("schemaVersion", 0);
    if (schema > kProfileSchemaVersion)
        r.warnings.push_back("profile schemaVersion " + std::to_string(schema) + " newer than supported; known fields read");
    // Migration: v0 (no schemaVersion) used the same layout as v1.
    p.schemaVersion = kProfileSchemaVersion;

    if (j.contains("name") && j["name"].is_string() && isSafeProfileName(j["name"].get<std::string>()))
        p.name = j["name"].get<std::string>();
    auto readBool = [&](const char* k, bool& out) {
        if (j.contains(k)) {
            if (j[k].is_boolean()) out = j[k].get<bool>();
            else r.warnings.push_back(std::string(k) + ": expected boolean");
        }
    };
    readBool("hideDuringCutscenes", p.hideDuringCutscenes);
    readBool("hideDuringPause", p.hideDuringPause);
    readBool("hideDuringLoading", p.hideDuringLoading);
    readBool("replaceVanillaHud", p.replaceVanillaHud);
    if (j.contains("gridSize")) p.gridSize = std::clamp(finiteOr(j["gridSize"], 8.0f), 0.0f, 64.0f);

    if (j.contains("widgets") && j["widgets"].is_array()) {
        for (const json& w : j["widgets"]) {
            if (p.widgets.size() >= kMaxWidgets) {
                r.warnings.push_back("more than 64 widgets, rest ignored");
                break;
            }
            if (!w.is_object() || !w.contains("id") || !w["id"].is_string()) {
                r.warnings.push_back("widget without id skipped");
                continue;
            }
            WidgetConfig c;
            c.id = w["id"].get<std::string>();
            if (!known.contains(c.id)) {
                r.warnings.push_back("unknown widget '" + c.id + "' skipped");
                continue;
            }
            if (p.find(c.id)) {
                r.warnings.push_back("duplicate widget '" + c.id + "' skipped");
                continue;
            }
            if (w.contains("enabled") && w["enabled"].is_boolean()) c.enabled = w["enabled"].get<bool>();
            if (w.contains("anchor") && w["anchor"].is_string()) {
                if (auto a = parseAnchor(w["anchor"].get<std::string>())) c.anchor = *a;
                else r.warnings.push_back(c.id + ": unknown anchor, top-left used");
            }
            if (w.contains("offset") && w["offset"].is_array() && w["offset"].size() == 2) {
                c.offset.x = std::clamp(finiteOr(w["offset"][0], 0.0f), -4000.0f, 4000.0f);
                c.offset.y = std::clamp(finiteOr(w["offset"][1], 0.0f), -4000.0f, 4000.0f);
            }
            if (w.contains("scale")) c.scale = std::clamp(finiteOr(w["scale"], 1.0f), 0.25f, 4.0f);
            if (w.contains("opacity")) c.opacity = std::clamp(finiteOr(w["opacity"], 1.0f), 0.0f, 1.0f);
            if (w.contains("zIndex") && w["zIndex"].is_number_integer()) c.zIndex = std::clamp(w["zIndex"].get<int>(), -1000, 1000);
            if (w.contains("visibility") && w["visibility"].is_string()) {
                const auto v = w["visibility"].get<std::string>();
                if (v == "in_vehicle") c.visibility = Visibility::InVehicle;
                else if (v == "on_foot") c.visibility = Visibility::OnFoot;
                else c.visibility = Visibility::Always;
            }
            if (w.contains("unit") && w["unit"].is_string()) {
                const auto u = w["unit"].get<std::string>();
                c.unit = (u == "mph") ? "mph" : "km/h";
            }
            if (w.contains("color")) c.color = parseColor(w["color"], c.color);
            if (w.contains("fontSize")) c.fontSize = std::clamp(finiteOr(w["fontSize"], 18.0f), 8.0f, 72.0f);
            p.widgets.push_back(std::move(c));
        }
    }
    return r;
}

std::string serializeProfile(const HudProfile& p) {
    json widgets = json::array();
    for (const auto& w : p.widgets) {
        widgets.push_back({
            {"id", w.id}, {"enabled", w.enabled}, {"anchor", std::string(anchorName(w.anchor))},
            {"offset", {w.offset.x, w.offset.y}}, {"scale", w.scale}, {"opacity", w.opacity},
            {"zIndex", w.zIndex}, {"visibility", std::string(visibilityName(w.visibility))},
            {"unit", w.unit}, {"color", colorString(w.color)}, {"fontSize", w.fontSize},
        });
    }
    json j = {
        {"schemaVersion", kProfileSchemaVersion}, {"name", p.name},
        {"hideDuringCutscenes", p.hideDuringCutscenes}, {"hideDuringPause", p.hideDuringPause},
        {"hideDuringLoading", p.hideDuringLoading}, {"replaceVanillaHud", p.replaceVanillaHud},
        {"gridSize", p.gridSize}, {"widgets", widgets},
    };
    return j.dump(2) + "\n";
}

} // namespace trainer::hud
