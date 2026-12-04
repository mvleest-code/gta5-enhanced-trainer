#include "hud/widgets/Widgets.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace trainer::hud {

float healthFraction(int health, int maxHealth) {
    constexpr int kDead = 100;
    if (maxHealth <= kDead) return std::clamp(maxHealth > 0 ? float(health) / float(maxHealth) : 0.0f, 0.0f, 1.0f);
    return std::clamp(float(health - kDead) / float(maxHealth - kDead), 0.0f, 1.0f);
}

namespace {

ImU32 withAlpha(ImU32 c, float a) {
    const auto alpha = static_cast<ImU32>(std::clamp(((c >> IM_COL32_A_SHIFT) & 0xFF) * a, 0.0f, 255.0f));
    return (c & ~IM_COL32_A_MASK) | (alpha << IM_COL32_A_SHIFT);
}

// Profile colours are RGBA (0xRRGGBBAA); ImGui uses ABGR.
ImU32 accent(const WidgetConfig& c) {
    const ImU32 r = (c.color >> 24) & 0xFF, g = (c.color >> 16) & 0xFF, b = (c.color >> 8) & 0xFF, a = c.color & 0xFF;
    return IM_COL32(r, g, b, a);
}

float fontPx(const WidgetDrawArgs& a) { return a.config->fontSize * a.scale; }

void text(const WidgetDrawArgs& a, ImVec2 p, ImU32 col, const char* s, float size) {
    a.dl->AddText(ImGui::GetFont(), size, p, withAlpha(col, a.opacity), s);
}

ImVec2 textSize(const char* s, float size) {
    return ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, s);
}

void panel(const WidgetDrawArgs& a, ImVec2 size) {
    a.dl->AddRectFilled(a.pos, {a.pos.x + size.x, a.pos.y + size.y}, withAlpha(a.theme->background, a.opacity),
                        a.theme->rounding * a.scale);
    if (a.demo) {
        const float fs = 11.0f * a.scale;
        text(a, {a.pos.x + size.x - textSize("DEMO", fs).x - 4 * a.scale, a.pos.y + 2 * a.scale}, a.theme->warning, "DEMO", fs);
    }
}

std::string formatMoney(std::int64_t v) {
    std::string digits = std::to_string(v < 0 ? -v : v);
    std::string out;
    int n = 0;
    for (auto it = digits.rbegin(); it != digits.rend(); ++it) {
        if (n && n % 3 == 0) out.push_back('.');
        out.push_back(*it);
        ++n;
    }
    out.push_back('$');
    if (v < 0) out.push_back('-');
    std::reverse(out.begin(), out.end());
    return out;
}

// ---------------------------------------------------------------- widgets

class HealthArmor final : public IHudWidget {
public:
    std::string_view id() const override { return "health_armor"; }
    std::string_view displayName() const override { return "Health & armor"; }
    WidgetConfig defaults() const override {
        WidgetConfig c; c.id = "health_armor"; c.anchor = Anchor::BottomLeft; c.offset = {24, -30}; c.opacity = 0.9f; c.zIndex = 10;
        return c;
    }
    ImVec2 measure(const GameSnapshot&, float s, const WidgetConfig&) const override { return {240 * s, 46 * s}; }
    bool hasData(const GameSnapshot& g, const WidgetConfig&) const override { return g.health && g.maxHealth; }
    void render(const GameSnapshot& g, const WidgetDrawArgs& a) const override {
        const float s = a.scale;
        const ImVec2 size = measure(g, s, *a.config);
        panel(a, size);
        const float barX = a.pos.x + 10 * s, barW = size.x - 20 * s, barH = 10 * s;
        auto bar = [&](float y, float frac, ImU32 col) {
            a.dl->AddRectFilled({barX, y}, {barX + barW, y + barH}, withAlpha(IM_COL32(255, 255, 255, 40), a.opacity), 3 * s);
            a.dl->AddRectFilled({barX, y}, {barX + barW * frac, y + barH}, withAlpha(col, a.opacity), 3 * s);
        };
        const float hf = healthFraction(*g.health, *g.maxHealth);
        bar(a.pos.y + 10 * s, hf, hf < 0.25f ? a.theme->danger : a.theme->health);
        const float af = (g.armour && g.maxArmour && *g.maxArmour > 0) ? std::clamp(float(*g.armour) / float(*g.maxArmour), 0.0f, 1.0f) : 0.0f;
        bar(a.pos.y + 26 * s, af, a.theme->armour);
    }
};

class Cash final : public IHudWidget {
public:
    std::string_view id() const override { return "cash"; }
    std::string_view displayName() const override { return "Cash"; }
    WidgetConfig defaults() const override {
        WidgetConfig c; c.id = "cash"; c.anchor = Anchor::TopRight; c.offset = {-24, 24}; c.zIndex = 20; c.color = 0x7CD992FF; c.fontSize = 24;
        return c;
    }
    ImVec2 measure(const GameSnapshot& g, float s, const WidgetConfig& c) const override {
        const std::string t = g.cash ? formatMoney(*g.cash) : "$0";
        const ImVec2 ts = textSize(t.c_str(), c.fontSize * s);
        return {ts.x + 24 * s, ts.y + 12 * s};
    }
    bool hasData(const GameSnapshot& g, const WidgetConfig&) const override { return g.cash.has_value(); }
    void render(const GameSnapshot& g, const WidgetDrawArgs& a) const override {
        const ImVec2 size = measure(g, a.scale, *a.config);
        panel(a, size);
        const std::string t = formatMoney(*g.cash);
        text(a, {a.pos.x + 12 * a.scale, a.pos.y + 6 * a.scale}, accent(*a.config), t.c_str(), fontPx(a));
    }
};

class Wanted final : public IHudWidget {
public:
    std::string_view id() const override { return "wanted"; }
    std::string_view displayName() const override { return "Wanted level"; }
    WidgetConfig defaults() const override {
        WidgetConfig c; c.id = "wanted"; c.anchor = Anchor::TopRight; c.offset = {-24, 76}; c.zIndex = 20; c.enabled = true; c.color = 0xF0B43CFF;
        return c;
    }
    ImVec2 measure(const GameSnapshot&, float s, const WidgetConfig&) const override { return {5 * 26 * s + 16 * s, 34 * s}; }
    bool hasData(const GameSnapshot& g, const WidgetConfig&) const override { return g.wantedLevel.has_value(); }
    void render(const GameSnapshot& g, const WidgetDrawArgs& a) const override {
        const float s = a.scale;
        panel(a, measure(g, s, *a.config));
        for (int i = 0; i < 5; ++i) {
            const ImVec2 c{a.pos.x + 8 * s + 13 * s + i * 26 * s, a.pos.y + 17 * s};
            ImVec2 pts[10];
            for (int k = 0; k < 10; ++k) {
                const float r = (k % 2 == 0 ? 10.0f : 4.2f) * s;
                const float ang = -3.14159265f / 2 + k * 3.14159265f / 5;
                pts[k] = {c.x + std::cos(ang) * r, c.y + std::sin(ang) * r};
            }
            const bool lit = i < *g.wantedLevel;
            if (lit) { // concave star = convex inner pentagon + 5 tip triangles
                const ImU32 col = withAlpha(accent(*a.config), a.opacity);
                const ImVec2 inner[5] = {pts[1], pts[3], pts[5], pts[7], pts[9]};
                a.dl->AddConvexPolyFilled(inner, 5, col);
                for (int k = 0; k < 10; k += 2) a.dl->AddTriangleFilled(pts[(k + 9) % 10], pts[k], pts[k + 1], col);
            }
            a.dl->AddPolyline(pts, 10, withAlpha(lit ? accent(*a.config) : a.theme->muted, a.opacity), 1.5f * s, ImDrawFlags_Closed);
        }
    }
};

class Speedometer final : public IHudWidget {
public:
    std::string_view id() const override { return "speedometer"; }
    std::string_view displayName() const override { return "Speedometer"; }
    WidgetConfig defaults() const override {
        WidgetConfig c; c.id = "speedometer"; c.anchor = Anchor::BottomRight; c.offset = {-32, -32}; c.scale = 1.2f;
        c.opacity = 0.95f; c.zIndex = 30; c.visibility = Visibility::InVehicle; c.color = 0x5AA0F0FF; c.fontSize = 40;
        return c;
    }
    ImVec2 measure(const GameSnapshot&, float s, const WidgetConfig& c) const override {
        return {std::max(150.0f * s, c.fontSize * s * 3.2f), c.fontSize * s + 30 * s};
    }
    bool hasData(const GameSnapshot& g, const WidgetConfig&) const override { return g.speedMs.has_value(); }
    void render(const GameSnapshot& g, const WidgetDrawArgs& a) const override {
        const ImVec2 size = measure(g, a.scale, *a.config);
        panel(a, size);
        const bool mph = a.config->unit == "mph";
        const float v = *g.speedMs * (mph ? 2.236936f : 3.6f); // m/s -> mph / km/h
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%d", static_cast<int>(std::lround(v)));
        const float fs = fontPx(a);
        const ImVec2 ts = textSize(buf, fs);
        text(a, {a.pos.x + size.x - ts.x - 12 * a.scale, a.pos.y + 4 * a.scale}, accent(*a.config), buf, fs);
        const char* unit = mph ? "mph" : "km/h";
        const float us = 14 * a.scale;
        text(a, {a.pos.x + size.x - textSize(unit, us).x - 12 * a.scale, a.pos.y + 8 * a.scale + ts.y}, a.theme->muted, unit, us);
    }
};

class VehicleInfoWidget final : public IHudWidget {
public:
    std::string_view id() const override { return "vehicle_info"; }
    std::string_view displayName() const override { return "Vehicle info"; }
    WidgetConfig defaults() const override {
        WidgetConfig c; c.id = "vehicle_info"; c.anchor = Anchor::BottomRight; c.offset = {-32, -130}; c.enabled = false;
        c.visibility = Visibility::InVehicle; c.zIndex = 30;
        return c;
    }
    ImVec2 measure(const GameSnapshot& g, float s, const WidgetConfig& c) const override {
        const std::string n = g.vehicle ? g.vehicle->displayName : "Vehicle";
        return {std::max(textSize(n.c_str(), c.fontSize * s).x, 120 * s) + 24 * s, c.fontSize * s * 2 + 16 * s};
    }
    bool hasData(const GameSnapshot& g, const WidgetConfig&) const override { return g.vehicle.has_value(); }
    void render(const GameSnapshot& g, const WidgetDrawArgs& a) const override {
        panel(a, measure(g, a.scale, *a.config));
        const float fs = fontPx(a);
        text(a, {a.pos.x + 12 * a.scale, a.pos.y + 6 * a.scale}, a.theme->text, g.vehicle->displayName.c_str(), fs);
        text(a, {a.pos.x + 12 * a.scale, a.pos.y + 8 * a.scale + fs}, g.vehicle->engineRunning ? a.theme->health : a.theme->muted,
             g.vehicle->engineRunning ? "Motor aan" : "Motor uit", fs * 0.8f);
    }
};

class WeaponAmmo final : public IHudWidget {
public:
    std::string_view id() const override { return "weapon_ammo"; }
    std::string_view displayName() const override { return "Weapon & ammo"; }
    WidgetConfig defaults() const override {
        WidgetConfig c; c.id = "weapon_ammo"; c.anchor = Anchor::BottomRight; c.offset = {-32, -32}; c.enabled = false;
        c.visibility = Visibility::OnFoot; c.zIndex = 25;
        return c;
    }
    ImVec2 measure(const GameSnapshot& g, float s, const WidgetConfig& c) const override {
        const std::string n = g.weapon ? g.weapon->label : "Weapon";
        return {std::max(textSize(n.c_str(), c.fontSize * s).x, 140 * s) + 24 * s, c.fontSize * s * 2 + 16 * s};
    }
    bool hasData(const GameSnapshot& g, const WidgetConfig&) const override { return g.weapon.has_value(); }
    void render(const GameSnapshot& g, const WidgetDrawArgs& a) const override {
        panel(a, measure(g, a.scale, *a.config));
        const float fs = fontPx(a);
        text(a, {a.pos.x + 12 * a.scale, a.pos.y + 6 * a.scale}, a.theme->text, g.weapon->label.c_str(), fs);
        char buf[48];
        if (g.weapon->clipAmmo && g.weapon->totalAmmo)
            std::snprintf(buf, sizeof(buf), "%d / %d", *g.weapon->clipAmmo, std::max(0, *g.weapon->totalAmmo - *g.weapon->clipAmmo));
        else if (g.weapon->totalAmmo)
            std::snprintf(buf, sizeof(buf), "%d", *g.weapon->totalAmmo);
        else
            std::snprintf(buf, sizeof(buf), "n/b");
        text(a, {a.pos.x + 12 * a.scale, a.pos.y + 8 * a.scale + fs}, accent(*a.config), buf, fs);
    }
};

class Clock final : public IHudWidget {
public:
    std::string_view id() const override { return "clock"; }
    std::string_view displayName() const override { return "Clock"; }
    WidgetConfig defaults() const override {
        WidgetConfig c; c.id = "clock"; c.anchor = Anchor::TopRight; c.offset = {-24, 124}; c.enabled = false; c.zIndex = 15;
        return c;
    }
    ImVec2 measure(const GameSnapshot&, float s, const WidgetConfig& c) const override {
        return {textSize("00:00", c.fontSize * s).x + 24 * s, c.fontSize * s + 12 * s};
    }
    bool hasData(const GameSnapshot& g, const WidgetConfig&) const override { return g.clockHours && g.clockMinutes; }
    void render(const GameSnapshot& g, const WidgetDrawArgs& a) const override {
        panel(a, measure(g, a.scale, *a.config));
        char buf[8];
        std::snprintf(buf, sizeof(buf), "%02d:%02d", *g.clockHours, *g.clockMinutes);
        text(a, {a.pos.x + 12 * a.scale, a.pos.y + 6 * a.scale}, a.theme->text, buf, fontPx(a));
    }
};

class Location final : public IHudWidget {
public:
    std::string_view id() const override { return "location"; }
    std::string_view displayName() const override { return "Location"; }
    WidgetConfig defaults() const override {
        WidgetConfig c; c.id = "location"; c.anchor = Anchor::BottomLeft; c.offset = {24, -90}; c.enabled = false; c.zIndex = 10;
        return c;
    }
    static std::string line(const GameSnapshot& g) {
        static const char* dirs[] = {"N", "NW", "W", "ZW", "Z", "ZO", "O", "NO"};
        std::string out;
        if (g.heading) {
            const int idx = static_cast<int>(std::lround(*g.heading / 45.0f)) % 8; // GTA heading: 0 = N, CCW
            out = std::string(dirs[(idx + 8) % 8]) + " | ";
        }
        out += g.street.empty() ? std::string("-") : g.street;
        return out;
    }
    ImVec2 measure(const GameSnapshot& g, float s, const WidgetConfig& c) const override {
        const float fs = c.fontSize * s;
        const float w = std::max(textSize(line(g).c_str(), fs).x, textSize(g.zone.c_str(), fs * 0.8f).x);
        return {w + 24 * s, fs * 1.8f + 16 * s};
    }
    bool hasData(const GameSnapshot& g, const WidgetConfig&) const override { return !g.street.empty() || !g.zone.empty(); }
    void render(const GameSnapshot& g, const WidgetDrawArgs& a) const override {
        panel(a, measure(g, a.scale, *a.config));
        const float fs = fontPx(a);
        text(a, {a.pos.x + 12 * a.scale, a.pos.y + 6 * a.scale}, a.theme->text, line(g).c_str(), fs);
        text(a, {a.pos.x + 12 * a.scale, a.pos.y + 8 * a.scale + fs}, a.theme->muted, g.zone.c_str(), fs * 0.8f);
    }
};

class Performance final : public IHudWidget {
public:
    std::string_view id() const override { return "performance"; }
    std::string_view displayName() const override { return "Performance (FPS)"; }
    WidgetConfig defaults() const override {
        WidgetConfig c; c.id = "performance"; c.anchor = Anchor::TopLeft; c.offset = {24, 24}; c.enabled = false; c.zIndex = 40; c.fontSize = 14;
        return c;
    }
    ImVec2 measure(const GameSnapshot&, float s, const WidgetConfig& c) const override {
        return {textSize("000 FPS  00.0 ms", c.fontSize * s).x + 24 * s, c.fontSize * s + 12 * s};
    }
    bool hasData(const GameSnapshot&, const WidgetConfig&) const override { return true; }
    void render(const GameSnapshot& g, const WidgetDrawArgs& a) const override {
        panel(a, measure(g, a.scale, *a.config));
        char buf[40];
        if (a.fps > 0) std::snprintf(buf, sizeof(buf), "%3.0f FPS  %4.1f ms", a.fps, a.frameTimeMs);
        else std::snprintf(buf, sizeof(buf), "meten...");
        text(a, {a.pos.x + 12 * a.scale, a.pos.y + 6 * a.scale}, a.theme->text, buf, fontPx(a));
    }
};

class TrainerStatus final : public IHudWidget {
public:
    std::string_view id() const override { return "trainer_status"; }
    std::string_view displayName() const override { return "Trainer status"; }
    WidgetConfig defaults() const override {
        WidgetConfig c; c.id = "trainer_status"; c.anchor = Anchor::TopLeft; c.offset = {24, 70}; c.enabled = false; c.zIndex = 40; c.fontSize = 14;
        c.color = 0x7CD992FF;
        return c;
    }
    static int activeCount(const GameSnapshot& g) { return static_cast<int>(std::count(g.toggles.begin(), g.toggles.end(), true)); }
    ImVec2 measure(const GameSnapshot& g, float s, const WidgetConfig& c) const override {
        const float fs = c.fontSize * s;
        float w = 0;
        for (int i = 0; i < kToggleCount; ++i)
            if (g.toggles[i]) w = std::max(w, textSize(toggleName(static_cast<Toggle>(i)), fs).x);
        return {w + 24 * s, activeCount(g) * (fs + 2 * s) + 12 * s};
    }
    bool hasData(const GameSnapshot& g, const WidgetConfig&) const override { return activeCount(g) > 0; }
    void render(const GameSnapshot& g, const WidgetDrawArgs& a) const override {
        panel(a, measure(g, a.scale, *a.config));
        const float fs = fontPx(a);
        float y = a.pos.y + 6 * a.scale;
        for (int i = 0; i < kToggleCount; ++i) {
            if (!g.toggles[i]) continue;
            text(a, {a.pos.x + 12 * a.scale, y}, accent(*a.config), toggleName(static_cast<Toggle>(i)), fs);
            y += fs + 2 * a.scale;
        }
    }
};

} // namespace

const std::vector<std::unique_ptr<IHudWidget>>& widgetRegistry() {
    static const auto registry = [] {
        std::vector<std::unique_ptr<IHudWidget>> r;
        r.push_back(std::make_unique<HealthArmor>());
        r.push_back(std::make_unique<Cash>());
        r.push_back(std::make_unique<Wanted>());
        r.push_back(std::make_unique<Speedometer>());
        r.push_back(std::make_unique<VehicleInfoWidget>());
        r.push_back(std::make_unique<WeaponAmmo>());
        r.push_back(std::make_unique<Clock>());
        r.push_back(std::make_unique<Location>());
        r.push_back(std::make_unique<Performance>());
        r.push_back(std::make_unique<TrainerStatus>());
        return r;
    }();
    return registry;
}

const IHudWidget* findWidget(std::string_view id) {
    for (const auto& w : widgetRegistry())
        if (w->id() == id) return w.get();
    return nullptr;
}

const std::set<std::string, std::less<>>& knownWidgetIds() {
    static const auto ids = [] {
        std::set<std::string, std::less<>> s;
        for (const auto& w : widgetRegistry()) s.emplace(w->id());
        return s;
    }();
    return ids;
}

HudProfile defaultProfile() {
    HudProfile p;
    for (const auto& w : widgetRegistry()) p.widgets.push_back(w->defaults());
    return p;
}

GameSnapshot demoSnapshot() {
    GameSnapshot s;
    s.session = SessionState::StoryReady;
    s.character = Character::Franklin;
    s.health = 160; s.maxHealth = 200; s.armour = 50; s.maxArmour = 100;
    s.cash = 123456; s.wantedLevel = 2;
    s.position = Vec3{0, 0, 0}; s.heading = 90.0f;
    s.inVehicle = true; s.speedMs = 27.8f;
    s.vehicle = VehicleInfo{"Demo Vehicle", true, true};
    s.weapon = WeaponInfo{0, "Demo Pistol", 12, 120};
    s.clockHours = 13; s.clockMinutes = 37;
    s.street = "Demo Street"; s.zone = "Demo District";
    s.toggles[static_cast<int>(Toggle::GodMode)] = true;
    return s;
}

} // namespace trainer::hud
