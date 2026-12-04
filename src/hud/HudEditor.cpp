#include "hud/HudEditor.hpp"

#include "hud/HudManager.hpp"

#include <imgui.h>

#include <algorithm>
#include <cstring>

namespace trainer::hud {

HudEditor& HudEditor::get() {
    static HudEditor e;
    return e;
}

namespace {
const char* kAnchors[] = {"top-left", "top-right", "center", "bottom-left", "bottom-right"};
const char* kVis[] = {"altijd", "alleen in voertuig", "alleen te voet"};

ImVec4 rgbaToVec(std::uint32_t c) {
    return {((c >> 24) & 0xFF) / 255.0f, ((c >> 16) & 0xFF) / 255.0f, ((c >> 8) & 0xFF) / 255.0f, (c & 0xFF) / 255.0f};
}
std::uint32_t vecToRgba(const ImVec4& v) {
    auto ch = [](float f) { return static_cast<std::uint32_t>(std::clamp(f, 0.0f, 1.0f) * 255.0f + 0.5f); };
    return (ch(v.x) << 24) | (ch(v.y) << 16) | (ch(v.z) << 8) | ch(v.w);
}
} // namespace

void HudEditor::drawPanel(ui::UiContext& ctx) {
    HudManager& hm = HudManager::get();
    HudProfile& p = hm.profile();

    ImGui::SeparatorText("HUD");
    if (ImGui::Checkbox("HUD tonen (altijd zichtbaar, ook met menu dicht)", &ctx.config.hud.enabled)) ctx.configChanged = true;
    ImGui::Checkbox("Edit mode (widgets slepen op het scherm)", &ctx.hudEditMode);
    ImGui::SameLine();
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Widgets zonder actuele data tonen gelabelde DEMO-waarden.\nEdit mode stopt zodra het menu sluit.");

    if (ImGui::Checkbox("Verbergen tijdens cutscenes", &p.hideDuringCutscenes)) dirty_ = true;
    ImGui::SameLine();
    if (ImGui::Checkbox("pauzemenu", &p.hideDuringPause)) dirty_ = true;
    ImGui::SameLine();
    if (ImGui::Checkbox("laadschermen", &p.hideDuringLoading)) dirty_ = true;
    if (ImGui::SliderFloat("Grid", &p.gridSize, 0.0f, 32.0f, "%.0f px")) dirty_ = true;

    ImGui::SeparatorText("Profiel");
    ImGui::Text("Actief: %s%s", p.name.c_str(), dirty_ ? " (niet opgeslagen)" : "");
    if (ImGui::BeginCombo("Laden", p.name.c_str())) {
        for (const auto& n : ctx.profileNames)
            if (ImGui::Selectable(n.c_str(), n == p.name) && ctx.loadProfile) {
                ctx.loadProfile(n);
                ctx.config.hud.profile = n;
                ctx.configChanged = true;
                dirty_ = false;
            }
        ImGui::EndCombo();
    }
    if (ImGui::Button("Opslaan") && ctx.saveProfile) {
        ctx.saveProfile(p);
        dirty_ = false;
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(180);
    ImGui::InputTextWithHint("##newname", "nieuwe naam", newProfileName_, sizeof(newProfileName_));
    ImGui::SameLine();
    const bool nameOk = isSafeProfileName(newProfileName_);
    ImGui::BeginDisabled(!nameOk);
    if (ImGui::Button("Opslaan als / dupliceren") && ctx.saveProfile) {
        p.name = newProfileName_;
        ctx.saveProfile(p);
        ctx.config.hud.profile = p.name;
        ctx.configChanged = true;
        newProfileName_[0] = 0;
        dirty_ = false;
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::BeginDisabled(p.name == "Default");
    if (ImGui::Button("Verwijder") && ctx.deleteProfile) ImGui::OpenPopup("confirm_delete");
    ImGui::EndDisabled();
    if (ImGui::BeginPopupModal("confirm_delete", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Profiel '%s' verwijderen?", p.name.c_str());
        if (ImGui::Button("Ja, verwijderen")) {
            ctx.deleteProfile(p.name);
            ctx.loadProfile("Default");
            ctx.config.hud.profile = "Default";
            ctx.configChanged = true;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Annuleren")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (ImGui::Button("Hele layout resetten")) ImGui::OpenPopup("confirm_reset");
    if (ImGui::BeginPopupModal("confirm_reset", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Alle widgets terug naar de standaardlayout?");
        if (ImGui::Button("Reset")) {
            HudProfile d = defaultProfile();
            d.name = p.name;
            hm.setProfile(d);
            dirty_ = true;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Annuleren")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (!ctx.profileIoStatus.empty()) ImGui::TextDisabled("%s", ctx.profileIoStatus.c_str());

    ImGui::SeparatorText("Widgets");
    if (ImGui::BeginTable("widgets", 2, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_Resizable)) {
        ImGui::TableSetupColumn("list", ImGuiTableColumnFlags_WidthFixed, 190);
        ImGui::TableNextColumn();
        for (auto& c : hm.profile().widgets) {
            const IHudWidget* w = findWidget(c.id);
            if (!w) continue;
            ImGui::PushID(c.id.c_str());
            if (ImGui::Checkbox("##en", &c.enabled)) dirty_ = true;
            ImGui::SameLine();
            if (ImGui::Selectable(std::string(w->displayName()).c_str(), selected_ == c.id)) selected_ = c.id;
            ImGui::PopID();
        }
        ImGui::TableNextColumn();
        if (WidgetConfig* c = hm.profile().find(selected_)) {
            const IHudWidget* w = findWidget(c->id);
            int anchor = static_cast<int>(c->anchor);
            if (ImGui::Combo("Anker", &anchor, kAnchors, IM_ARRAYSIZE(kAnchors))) {
                c->anchor = static_cast<Anchor>(anchor);
                dirty_ = true;
            }
            if (ImGui::DragFloat2("Offset", &c->offset.x, 1.0f, -4000.0f, 4000.0f, "%.0f")) dirty_ = true;
            if (ImGui::SliderFloat("Schaal", &c->scale, 0.25f, 4.0f, "%.2f")) dirty_ = true;
            if (ImGui::SliderFloat("Opacity", &c->opacity, 0.0f, 1.0f, "%.2f")) dirty_ = true;
            if (ImGui::SliderFloat("Font", &c->fontSize, 8.0f, 72.0f, "%.0f")) dirty_ = true;
            if (ImGui::SliderInt("Z-order", &c->zIndex, -100, 100)) dirty_ = true;
            int vis = static_cast<int>(c->visibility);
            if (ImGui::Combo("Zichtbaar", &vis, kVis, IM_ARRAYSIZE(kVis))) {
                c->visibility = static_cast<Visibility>(vis);
                dirty_ = true;
            }
            ImVec4 col = rgbaToVec(c->color);
            if (ImGui::ColorEdit4("Kleur", &col.x, ImGuiColorEditFlags_AlphaBar)) {
                c->color = vecToRgba(col);
                dirty_ = true;
            }
            if (c->id == "speedometer") {
                bool mph = c->unit == "mph";
                if (ImGui::Checkbox("mph i.p.v. km/h", &mph)) {
                    c->unit = mph ? "mph" : "km/h";
                    dirty_ = true;
                }
            }
            if (w && ImGui::Button("Reset widget")) {
                const bool en = c->enabled;
                *c = w->defaults();
                c->enabled = en;
                dirty_ = true;
            }
        }
        ImGui::EndTable();
    }
}

void HudEditor::drawOverlay(ui::UiContext& ctx) {
    if (!ctx.hudEditMode) {
        dragging_.clear();
        return;
    }
    HudManager& hm = HudManager::get();
    ImGuiIO& io = ImGui::GetIO();
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const Vec2 vp{ctx.viewportW, ctx.viewportH};
    const float vs = viewportScale(vp, ctx.config.menu.uiScale);
    const bool overUi = ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow) || ImGui::IsAnyItemActive();

    // safe area guide
    dl->AddRect({vp.x * 0.02f, vp.y * 0.02f}, {vp.x * 0.98f, vp.y * 0.98f}, IM_COL32(255, 255, 255, 40), 0.0f, 1.0f);

    for (const auto& [id, r] : hm.lastRects()) {
        const bool sel = id == selected_;
        dl->AddRect({r.x - 2, r.y - 2}, {r.x + r.w + 2, r.y + r.h + 2}, sel ? IM_COL32(255, 200, 60, 255) : IM_COL32(255, 255, 255, 120),
                    4.0f, sel ? 2.0f : 1.0f);
        const bool hovered = io.MousePos.x >= r.x && io.MousePos.x <= r.x + r.w && io.MousePos.y >= r.y && io.MousePos.y <= r.y + r.h;
        if (hovered && !overUi && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && dragging_.empty()) {
            dragging_ = id;
            selected_ = id;
            grabX_ = io.MousePos.x - r.x;
            grabY_ = io.MousePos.y - r.y;
        }
    }
    if (!dragging_.empty()) {
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            dragging_.clear();
            return;
        }
        WidgetConfig* c = hm.profile().find(dragging_);
        auto it = hm.lastRects().find(dragging_);
        if (c && it != hm.lastRects().end()) {
            const Rect& r = it->second;
            const Vec2 tl{io.MousePos.x - grabX_, io.MousePos.y - grabY_};
            Vec2 off = offsetFromPosition(c->anchor, tl, {r.w, r.h}, vp, vs);
            off.x = snapToGrid(off.x, hm.profile().gridSize);
            off.y = snapToGrid(off.y, hm.profile().gridSize);
            c->offset = off;
            dirty_ = true;
        }
    }
}

} // namespace trainer::hud
