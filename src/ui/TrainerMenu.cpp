#include "ui/TrainerMenu.hpp"

#include "core/Catalog.hpp"
#include "core/MoneyMath.hpp"
#include "hud/HudEditor.hpp"
#include "hud/HudManager.hpp"
#include "hud/widgets/Widgets.hpp"

#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace trainer::ui {
namespace {

enum class Page { Dashboard, Player, Money, Weapons, Vehicles, Teleport, World, HudEditor, Settings, Diagnostics, Count };
const char* kPageNames[] = {"Dashboard", "Player", "Money", "Weapons", "Vehicles", "Teleport", "World", "HUD Editor", "Settings", "Diagnostics"};

struct MenuState {
    Page page = Page::Dashboard;
    std::uint64_t lastCmd = 0;
    std::string lastRejected;
    // money
    char moneyInput[24] = "";
    Command pendingMoney;
    std::string moneyConfirmText;
    // weapons / vehicles search
    char weaponFilter[32] = "";
    bool fitWeaponUpgrades = true;
    char vehicleFilter[32] = "";
    int vehicleSort = 0;
    std::string_view vehicleGroup;
    std::string_view vehicleCategory;
    char customModel[33] = "";
    char plate[9] = "";
    bool warpIn = true;
    int flightBoost = kDefaultFlightBoost;
    int primary = -1, secondary = -1;
    // teleport
    float tp[3] = {0, 0, 0};
    char locationFilter[64] = "";
    // world
    int hour = 12, minute = 0;
    std::string displayedSettingsProfile;
    char settingsProfileName[49] = "";
    int armour = 100, wanted = 0;
};
MenuState& M() {
    static MenuState m;
    return m;
}

bool gameplayReady(const UiContext& c) { return c.snapshot->session == SessionState::StoryReady && c.queue->accepting(); }

void send(UiContext& c, Command cmd) {
    if (auto id = c.queue->push(std::move(cmd))) {
        M().lastCmd = *id;
        M().lastRejected.clear();
    } else {
        M().lastRejected = "Commando geweigerd: " + c.snapshot->sessionReason;
    }
}

void sendSimple(UiContext& c, CommandType t) {
    Command cmd;
    cmd.type = t;
    send(c, std::move(cmd));
}

void toggleRow(UiContext& c, Toggle t, const char* tooltip = nullptr) {
    bool v = c.snapshot->toggles[static_cast<int>(t)];
    if (ImGui::Checkbox(toggleName(t), &v)) {
        Command cmd;
        cmd.type = CommandType::SetToggle;
        cmd.toggle = t;
        cmd.flag = v;
        send(c, std::move(cmd));
    }
    if (tooltip && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tooltip);
}

bool containsCI(std::string_view hay, const char* needle) {
    if (!*needle) return true;
    std::string h(hay), n(needle);
    std::transform(h.begin(), h.end(), h.begin(), [](unsigned char ch) { return std::tolower(ch); });
    std::transform(n.begin(), n.end(), n.begin(), [](unsigned char ch) { return std::tolower(ch); });
    return h.find(n) != std::string::npos;
}

std::string money(std::int64_t v) {
    std::string d = std::to_string(v), out;
    for (std::size_t i = 0; i < d.size(); ++i) {
        if (i && (d.size() - i) % 3 == 0) out.push_back('.');
        out.push_back(d[i]);
    }
    return "$" + out;
}

void bar(const char* label, float frac, const char* overlay) {
    ImGui::TextUnformatted(label);
    ImGui::SameLine(110);
    ImGui::ProgressBar(frac, {-1, 0}, overlay);
}

// ---------------------------------------------------------------- pages

void pageDashboard(UiContext& c) {
    const GameSnapshot& s = *c.snapshot;
    ImGui::SeparatorText("Status");
    ImGui::Text("Sessie: %s", sessionStateName(s.session));
    ImGui::SameLine();
    ImGui::TextDisabled("(%s)", s.sessionReason.c_str());
    ImGui::Text("Build: %s", c.buildSummary.c_str());
    ImGui::Text("Renderer: %s", c.renderer.state.c_str());
    ImGui::SeparatorText("Speler");
    ImGui::Text("Personage: %s", characterName(s.character));
    ImGui::Text("Saldo: %s", s.cash ? money(*s.cash).c_str() : "n.v.t.");
    if (s.position) ImGui::Text("Positie: %.1f, %.1f, %.1f", s.position->x, s.position->y, s.position->z);
    ImGui::Text("Voertuig: %s", s.vehicle ? s.vehicle->displayName.c_str() : "-");
    if (!s.street.empty()) ImGui::Text("Locatie: %s, %s", s.street.c_str(), s.zone.c_str());
    ImGui::SeparatorText("Actieve functies");
    bool any = false;
    for (int i = 0; i < kToggleCount; ++i)
        if (s.toggles[i]) {
            ImGui::BulletText("%s", toggleName(static_cast<Toggle>(i)));
            any = true;
        }
    if (!any) ImGui::TextDisabled("Geen");
}

void pagePlayer(UiContext& c) {
    const GameSnapshot& s = *c.snapshot;
    MenuState& m = M();
    ImGui::Text("PLAYER");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 80);
    ImGui::TextDisabled("%s", characterName(s.character));
    ImGui::Separator();
    toggleRow(c, Toggle::GodMode, "Onkwetsbaar. Wordt elke tick opnieuw gezet; uitzetten herstelt alleen wat de trainer veranderde.");
    toggleRow(c, Toggle::InfiniteStamina);
    toggleRow(c, Toggle::NeverWanted, "Wist het wanted level zodra het boven 0 komt.");
    toggleRow(c, Toggle::SuperJump);
    toggleRow(c, Toggle::FastRun);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(160);
    float runSpeed = std::clamp(s.runSpeedMultiplier, 1.0f, 1.49f);
    if (ImGui::SliderFloat("##run", &runSpeed, 1.0f, 1.49f, "x%.2f")) {
        Command cmd;
        cmd.type = CommandType::SetRunSpeed;
        cmd.f[0] = runSpeed;
        send(c, std::move(cmd));
    }
    toggleRow(c, Toggle::Invisible);

    ImGui::SeparatorText("Health & armor");
    char buf[32];
    if (s.health && s.maxHealth) {
        std::snprintf(buf, sizeof(buf), "%d / %d", *s.health, *s.maxHealth);
        bar("Health", hud::healthFraction(*s.health, *s.maxHealth), buf);
    }
    if (s.armour && s.maxArmour && *s.maxArmour > 0) {
        std::snprintf(buf, sizeof(buf), "%d / %d", *s.armour, *s.maxArmour);
        bar("Armor", std::clamp(float(*s.armour) / float(*s.maxArmour), 0.0f, 1.0f), buf);
    }
    if (ImGui::Button("Heal player")) sendSimple(c, CommandType::HealPlayer);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(140);
    ImGui::SliderInt("##armour", &m.armour, 0, s.maxArmour.value_or(100));
    ImGui::SameLine();
    if (ImGui::Button("Set armor")) {
        Command cmd;
        cmd.type = CommandType::SetArmour;
        cmd.i[0] = m.armour;
        send(c, std::move(cmd));
    }

    if (ImGui::Button("Parachute geven")) sendSimple(c, CommandType::GiveParachute);
    ImGui::SameLine();
    toggleRow(c, Toggle::AutoParachute, "Vult je parachute aan zodra je er weer een kunt dragen.");

    ImGui::SeparatorText("Wanted level");
    ImGui::Text("Huidig: %d", s.wantedLevel.value_or(0));
    ImGui::SameLine();
    if (ImGui::Button("Wissen")) sendSimple(c, CommandType::ClearWanted);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(120);
    ImGui::SliderInt("##wanted", &m.wanted, 0, 5);
    ImGui::SameLine();
    if (ImGui::Button("Instellen")) {
        Command cmd;
        cmd.type = CommandType::SetWanted;
        cmd.i[0] = m.wanted;
        send(c, std::move(cmd));
    }
    ImGui::Spacing();
    if (ImGui::Button("Restore defaults")) sendSimple(c, CommandType::RestoreDefaults);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Zet alle trainer-toggles uit en herstelt alleen tijdelijke effecten.\nGeld, wapens, saves en gespawnde voertuigen blijven ongemoeid.");
}

void queueMoney(UiContext& c, money::Op op, std::int64_t amount) {
    MenuState& m = M();
    const auto& s = *c.snapshot;
    if (!s.cash) {
        m.lastRejected = "Saldo onbekend";
        return;
    }
    const auto r = money::apply(op, *s.cash, amount);
    if (!r.ok()) {
        m.lastRejected = std::string(money::errorText(r.error));
        return;
    }
    Command cmd;
    cmd.type = CommandType::Money;
    cmd.moneyOp = op;
    cmd.amount = amount;
    if (money::needsConfirmation(op, *s.cash, r.newBalance)) {
        m.pendingMoney = cmd;
        m.moneyConfirmText = "Saldo van " + std::string(characterName(s.character)) + " wijzigen van " + money(*s.cash) +
                             " naar " + money(r.newBalance) + "?";
        ImGui::OpenPopup("confirm_money");
    } else {
        send(c, std::move(cmd));
    }
}

void pageMoney(UiContext& c) {
    const GameSnapshot& s = *c.snapshot;
    MenuState& m = M();
    ImGui::TextWrapped("Wijzigt het saldo van het actieve story-personage via SPx_TOTAL_CASH. De wijziging wordt pas permanent "
                       "wanneer jij de game normaal opslaat. Test eerst op een aparte save.");
    ImGui::SeparatorText("Saldo");
    ImGui::Text("%s: %s", characterName(s.character), s.cash ? money(*s.cash).c_str() : "onbekend");
    const bool known = s.character != Character::Unknown && s.cash.has_value();
    ImGui::BeginDisabled(!known);
    ImGui::SetNextItemWidth(220);
    ImGui::InputTextWithHint("Bedrag", "bijv. 250.000", m.moneyInput, sizeof(m.moneyInput));
    const auto amount = money::parseAmount(m.moneyInput);
    ImGui::BeginDisabled(!amount);
    if (ImGui::Button("Add")) queueMoney(c, money::Op::Add, *amount);
    ImGui::SameLine();
    if (ImGui::Button("Subtract")) queueMoney(c, money::Op::Subtract, *amount);
    ImGui::SameLine();
    if (ImGui::Button("Set")) queueMoney(c, money::Op::Set, *amount);
    ImGui::EndDisabled();
    if (*m.moneyInput && !amount) ImGui::TextColored({0.9f, 0.4f, 0.4f, 1}, "Ongeldig bedrag (0 t/m 2.147.483.647, geen decimalen)");
    ImGui::SeparatorText("Snel");
    if (ImGui::Button("+$10.000")) queueMoney(c, money::Op::Add, 10'000);
    ImGui::SameLine();
    if (ImGui::Button("+$100.000")) queueMoney(c, money::Op::Add, 100'000);
    ImGui::SameLine();
    if (ImGui::Button("+$1.000.000")) queueMoney(c, money::Op::Add, 1'000'000);
    ImGui::EndDisabled();
    if (!known) ImGui::TextDisabled("Alleen beschikbaar als Michael, Franklin of Trevor actief is.");

    if (ImGui::BeginPopupModal("confirm_money", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted(m.moneyConfirmText.c_str());
        if (ImGui::Button("Bevestigen")) {
            send(c, m.pendingMoney);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Annuleren") || ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

void pageWeapons(UiContext& c) {
    const GameSnapshot& s = *c.snapshot;
    MenuState& m = M();
    toggleRow(c, Toggle::InfiniteAmmo);
    ImGui::SameLine();
    toggleRow(c, Toggle::NoReload);
    toggleRow(c, Toggle::RapidFire, "Houd de schietknop ingedrukt voor snelvuur met gewone vuurwapens.");
    ImGui::SetNextItemWidth(200);
    int intervalMs = c.snapshot->rapidFireIntervalMs;
    if (ImGui::SliderInt("Snelvuurinterval", &intervalMs, kMinRapidFireIntervalMs,
                         kMaxRapidFireIntervalMs, intervalMs == 0 ? "Maximaal" : "%d ms", ImGuiSliderFlags_AlwaysClamp)) {
        Command cmd;
        cmd.type = CommandType::SetRapidFireInterval;
        cmd.i[0] = intervalMs;
        send(c, std::move(cmd));
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Maximaal vuurt eenmaal per gameframe. Een hoger interval vertraagt het snelvuur.");
    ImGui::Checkbox("Upgrades monteren bij geven", &m.fitWeaponUpgrades);
    if (ImGui::Button("Alle wapens geven")) {
        Command cmd;
        cmd.type = CommandType::GiveAllWeapons;
        cmd.flag = m.fitWeaponUpgrades;
        send(c, std::move(cmd));
    }
    ImGui::SameLine();
    if (ImGui::Button("Wapens in bezit upgraden")) sendSimple(c, CommandType::UpgradeOwnedWeapons);
    if (s.weapon) {
        ImGui::SeparatorText("Wapen in hand");
        ImGui::TextUnformatted(s.weapon->label.c_str());
        const auto chooseUpgrade = [&](CommandType type, int index) {
            Command cmd;
            cmd.type = type;
            cmd.weaponHash = s.weapon->hash;
            cmd.i[0] = index;
            send(c, std::move(cmd));
        };
        const auto upgrades = catalog::weaponUpgrades(s.weapon->hash);
        if (!s.weapon->availableUpgrades.empty() &&
            ImGui::BeginCombo("Onderdelen", "Kies een onderdeel", ImGuiComboFlags_HeightLarge)) {
            for (const int i : s.weapon->availableUpgrades) {
                ImGui::PushID(i);
                if (ImGui::Selectable(upgrades[i].label))
                    chooseUpgrade(CommandType::FitWeaponComponent, i);
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }
        if (s.weapon->tintCount > 1) {
            const auto current = std::to_string(s.weapon->tint + 1);
            if (ImGui::BeginCombo("Kleur", current.c_str())) {
                for (int i = 0; i < s.weapon->tintCount; ++i) {
                    const auto label = std::to_string(i + 1);
                    if (ImGui::Selectable(label.c_str(), i == s.weapon->tint))
                        chooseUpgrade(CommandType::SetWeaponTint, i);
                }
                ImGui::EndCombo();
            }
        }
    }
    if (ImGui::Button("Ammo bijvullen (huidig wapen)")) sendSimple(c, CommandType::RefillAmmo);
    ImGui::SeparatorText("Wapen geven");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##wf", "zoeken...", m.weaponFilter, sizeof(m.weaponFilter));
    if (ImGui::BeginChild("weapons", {0, 0}, ImGuiChildFlags_Borders)) {
        for (const auto& w : catalog::weapons()) {
            if (!containsCI(w.label, m.weaponFilter) && !containsCI(w.name, m.weaponFilter)) continue;
            ImGui::PushID(w.name.data());
            if (ImGui::Selectable(std::string(w.label).c_str())) {
                Command cmd;
                cmd.type = CommandType::GiveWeapon;
                cmd.text = std::string(w.name);
                cmd.flag = m.fitWeaponUpgrades;
                send(c, std::move(cmd));
            }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
}

void pageVehicles(UiContext& c) {
    const GameSnapshot& s = *c.snapshot;
    MenuState& m = M();
    ImGui::BeginDisabled(!s.inVehicle);
    if (ImGui::Button("Repair")) sendSimple(c, CommandType::RepairVehicle);
    ImGui::SameLine();
    if (ImGui::Button("Wash")) sendSimple(c, CommandType::WashVehicle);
    ImGui::EndDisabled();
    ImGui::SameLine();
    toggleRow(c, Toggle::VehicleGodMode, "Alleen voor het voertuig dat je bestuurt.");
    if (!s.inVehicle) ImGui::TextDisabled("Repair/Wash: stap eerst in een voertuig.");

    ImGui::SetNextItemWidth(200);
    ImGui::SliderInt("Booststerkte", &m.flightBoost, kMinFlightBoost, kMaxFlightBoost,
                     "+%d m/s", ImGuiSliderFlags_AlwaysClamp);
    ImGui::BeginDisabled(!s.inVehicle);
    if (ImGui::Button("Vluchtboost")) {
        Command cmd;
        cmd.type = CommandType::BoostAircraft;
        cmd.i[0] = m.flightBoost;
        send(c, std::move(cmd));
    }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
        ImGui::SetTooltip("Extra snelheid terwijl je een vliegtuig of helikopter bestuurt in de lucht.");
    }

    ImGui::SeparatorText("Spawnen");
    ImGui::Checkbox("Direct instappen", &m.warpIn);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(110);
    ImGui::InputTextWithHint("Kenteken", "max 8", m.plate, sizeof(m.plate));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(70);
    ImGui::InputInt("Kleur 1", &m.primary, 0);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(70);
    ImGui::InputInt("Kleur 2", &m.secondary, 0);
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("GTA kleurindex 0-160, -1 = standaard");
    m.primary = std::clamp(m.primary, -1, 160);
    m.secondary = std::clamp(m.secondary, -1, 160);
    auto spawn = [&](const std::string& model) {
        Command cmd;
        cmd.type = CommandType::SpawnVehicle;
        cmd.text = model;
        cmd.text2 = m.plate;
        cmd.flag = m.warpIn;
        cmd.i[0] = m.primary;
        cmd.i[1] = m.secondary;
        send(c, std::move(cmd));
    };
    ImGui::SetNextItemWidth(220);
    ImGui::InputTextWithHint("##custom", "modelnaam, bijv. adder", m.customModel, sizeof(m.customModel));
    ImGui::SameLine();
    ImGui::BeginDisabled(!catalog::isValidModelName(m.customModel));
    if (ImGui::Button("Spawn model")) spawn(m.customModel);
    ImGui::EndDisabled();
    ImGui::SameLine();
    char label[64];
    std::snprintf(label, sizeof(label), "Gespawnde voertuigen opruimen (%d)", s.spawnedVehicleCount);
    if (ImGui::Button(label)) sendSimple(c, CommandType::DeleteSpawnedVehicles);
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##vf", "Zoek op naam, model of type", m.vehicleFilter, sizeof(m.vehicleFilter));
    constexpr const char* groups[] = {
        "Alles", "Weg", "Motoren en fietsen", "Water", "Lucht", "Aanhangers", "Spoor", "Speciaal"
    };
    const auto models = catalog::vehicles();
    const auto topSpeed = [&](const catalog::VehicleEntry* vehicle) {
        return s.vehicleTopSpeeds ? (*s.vehicleTopSpeeds)[vehicle - models.data()] : 0.0f;
    };
    if (ImGui::BeginTabBar("vehicleGroups", ImGuiTabBarFlags_FittingPolicyScroll)) {
        for (const char* group : groups) {
            if (!ImGui::BeginTabItem(group)) continue;
            const bool showAll = group == groups[0];
            if (m.vehicleGroup != group) {
                m.vehicleGroup = group;
                m.vehicleCategory = {};
            }
            ImGui::SetNextItemWidth(160);
            if (ImGui::BeginCombo("Type", m.vehicleCategory.empty() ? "Alle types" : m.vehicleCategory.data())) {
                std::vector<std::string_view> categories;
                for (const auto& vehicle : models) {
                    if (showAll || vehicle.group == group) categories.push_back(vehicle.category);
                }
                std::sort(categories.begin(), categories.end());
                categories.erase(std::unique(categories.begin(), categories.end()), categories.end());
                if (ImGui::Selectable("Alle types", m.vehicleCategory.empty())) m.vehicleCategory = {};
                for (const auto category : categories) {
                    if (ImGui::Selectable(category.data(), m.vehicleCategory == category)) m.vehicleCategory = category;
                }
                ImGui::EndCombo();
            }
            ImGui::SameLine();
            ImGui::SetNextItemWidth(170);
            ImGui::Combo("Sorteren", &m.vehicleSort, "Standaard\0Snelste eerst\0Langzaamste eerst\0");

            std::vector<const catalog::VehicleEntry*> matches;
            for (const auto& vehicle : models) {
                if (!showAll && vehicle.group != group) continue;
                if (!m.vehicleCategory.empty() && vehicle.category != m.vehicleCategory) continue;
                if (containsCI(vehicle.label, m.vehicleFilter) ||
                    containsCI(vehicle.model, m.vehicleFilter) ||
                    containsCI(vehicle.category, m.vehicleFilter)) {
                    matches.push_back(&vehicle);
                }
            }
            if (m.vehicleSort != 0 && s.vehicleTopSpeeds) {
                const bool fastestFirst = m.vehicleSort == 1;
                std::stable_sort(matches.begin(), matches.end(), [&](const auto* a, const auto* b) {
                    const float speedA = topSpeed(a);
                    const float speedB = topSpeed(b);
                    if (speedA == 0.0f || speedB == 0.0f) return speedA > speedB;
                    return fastestFirst ? speedA > speedB : speedA < speedB;
                });
            }

            if (ImGui::BeginChild("vehicles", {0, 0}, ImGuiChildFlags_Borders)) {
                if (matches.empty()) ImGui::TextDisabled("Geen voertuigen gevonden.");
                if (ImGui::BeginTable("vt", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
                    ImGui::TableSetupColumn("Voertuig");
                    ImGui::TableSetupColumn("Modelnaam");
                    ImGui::TableSetupColumn("Type");
                    ImGui::TableSetupColumn("Top (km/u)", ImGuiTableColumnFlags_WidthFixed);
                    ImGui::TableHeadersRow();

                    ImGuiListClipper clipper;
                    clipper.Begin(static_cast<int>(matches.size()));
                    while (clipper.Step()) {
                        for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                            const auto& vehicle = *matches[i];
                            ImGui::TableNextRow();
                            ImGui::TableNextColumn();
                            ImGui::PushID(vehicle.model.data());
                            if (ImGui::Selectable(vehicle.label.data(), false, ImGuiSelectableFlags_SpanAllColumns)) {
                                spawn(std::string(vehicle.model));
                            }
                            ImGui::PopID();
                            ImGui::TableNextColumn();
                            ImGui::TextDisabled("%s", vehicle.model.data());
                            ImGui::TableNextColumn();
                            ImGui::TextDisabled("%s", vehicle.category.data());
                            ImGui::TableNextColumn();
                            const float speed = topSpeed(&vehicle);
                            if (speed > 0.0f) {
                                const float rounded = std::round(speed);
                                const ImVec4 color = rounded < 100 ? ImVec4(0.55f, 0.75f, 1.0f, 1.0f)
                                    : rounded < 160 ? ImVec4(0.55f, 0.85f, 0.60f, 1.0f)
                                    : rounded < 220 ? ImVec4(1.0f, 0.73f, 0.42f, 1.0f)
                                    : ImVec4(0.85f, 0.69f, 1.0f, 1.0f);
                                ImGui::TextColored(color, "%.0f", rounded);
                                if (ImGui::IsItemHovered())
                                    ImGui::SetTooltip("Geschatte topsnelheid zonder upgrades");
                            } else {
                                ImGui::TextDisabled("-");
                            }
                        }
                    }
                    ImGui::EndTable();
                }
            }
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}

void pageTeleport(UiContext& c) {
    const GameSnapshot& s = *c.snapshot;
    MenuState& m = M();
    ImGui::BeginDisabled(!s.waypointActive);
    if (ImGui::Button("Naar waypoint")) sendSimple(c, CommandType::TeleportWaypoint);
    ImGui::EndDisabled();
    if (!s.waypointActive) {
        ImGui::SameLine();
        ImGui::TextDisabled("zet eerst een waypoint op de kaart");
    }
    ImGui::TextDisabled("Bestuur je een voertuig, dan gaat het voertuig mee.");
    ImGui::SeparatorText("Coordinaten");
    if (s.position && ImGui::Button("Huidige positie invullen")) {
        m.tp[0] = s.position->x;
        m.tp[1] = s.position->y;
        m.tp[2] = s.position->z;
    }
    ImGui::SetNextItemWidth(360);
    ImGui::InputFloat3("X / Y / Z", m.tp, "%.1f");
    ImGui::SameLine();
    if (ImGui::Button("Teleport")) {
        Command cmd;
        cmd.type = CommandType::TeleportCoords;
        std::copy(std::begin(m.tp), std::end(m.tp), cmd.f);
        send(c, std::move(cmd));
    }
    ImGui::SeparatorText("Bestemmingen");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##locationFilter", "Zoek een locatie", m.locationFilter, sizeof(m.locationFilter));

    const auto teleportTo = [&c](float x, float y, float z, bool requireGround) {
        Command cmd;
        cmd.type = CommandType::TeleportCoords;
        cmd.f[0] = x;
        cmd.f[1] = y;
        cmd.f[2] = z;
        cmd.flag = requireGround;
        send(c, std::move(cmd));
    };
    const auto drawLocations = [&](std::span<const catalog::LocationEntry> locations, bool requireGround = false) {
        for (const auto& location : locations) {
            if (!containsCI(location.label, m.locationFilter)) continue;
            if (ImGui::Selectable(std::string(location.label).c_str()))
                teleportTo(location.x, location.y, location.z, requireGround);
        }
    };
    ImGui::SeparatorText("Ammu-Nation");
    drawLocations(catalog::ammuNationLocations());
    ImGui::SeparatorText("Stripclubs");
    drawLocations(catalog::stripClubs(), true);
    ImGui::SeparatorText("Koopbare panden");
    ImGui::TextDisabled("Koop bij het bord met het juiste personage zodra het pand beschikbaar is.");
    if (ImGui::BeginTable("properties", 2, ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Pand");
        ImGui::TableSetupColumn("Koper", ImGuiTableColumnFlags_WidthFixed);
        ImGui::TableHeadersRow();
        for (const auto& property : catalog::properties()) {
            if (!containsCI(property.label, m.locationFilter)) continue;
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            if (ImGui::Selectable(property.label, false, ImGuiSelectableFlags_SpanAllColumns))
                teleportTo(property.x, property.y, 0.0f, true);
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s", property.buyers);
        }
        ImGui::EndTable();
    }
    ImGui::SeparatorText("Schuilplaatsen en andere locaties");
    drawLocations(catalog::locations());
}

void pageWorld(UiContext& c) {
    const GameSnapshot& s = *c.snapshot;
    MenuState& m = M();
    ImGui::SeparatorText("Tijd");
    if (s.clockHours && s.clockMinutes) ImGui::Text("In-game tijd: %02d:%02d", *s.clockHours, *s.clockMinutes);
    ImGui::SetNextItemWidth(160);
    ImGui::SliderInt("Uur", &m.hour, 0, 23);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(160);
    ImGui::SliderInt("Minuut", &m.minute, 0, 59);
    ImGui::SameLine();
    if (ImGui::Button("Tijd instellen")) {
        Command cmd;
        cmd.type = CommandType::SetClock;
        cmd.i[0] = m.hour;
        cmd.i[1] = m.minute;
        send(c, std::move(cmd));
    }
    toggleRow(c, Toggle::FreezeClock);
    toggleRow(c, Toggle::SlowMotion);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(160);
    float timeScale = c.snapshot->timeScale;
    if (ImGui::SliderFloat("##ts", &timeScale, 0.1f, 1.0f, "x%.2f")) {
        Command cmd;
        cmd.type = CommandType::SetTimeScale;
        cmd.f[0] = timeScale;
        send(c, std::move(cmd));
    }
    ImGui::SeparatorText("Weer");
    int col = 0;
    for (const auto& w : catalog::weatherTypes()) {
        if (col++ % 4) ImGui::SameLine();
        if (ImGui::Button(std::string(w.label).c_str(), {140, 0})) {
            Command cmd;
            cmd.type = CommandType::SetWeather;
            cmd.text = std::string(w.name);
            send(c, std::move(cmd));
        }
    }
    if (ImGui::Button("Weer weer dynamisch maken")) sendSimple(c, CommandType::ClearWeather);
}

void pageSettings(UiContext& c) {
    if (ImGui::Checkbox("Richtkruis bij wapen in hand", &c.config.hud.crosshair)) c.configChanged = true;
    ImGui::SeparatorText("Menu");
    const auto names = allowedHotkeyNames();
    if (ImGui::BeginCombo("Menu-toets", c.config.menu.toggleKey.c_str())) {
        for (const auto& n : names)
            if (ImGui::Selectable(n.c_str(), n == c.config.menu.toggleKey)) {
                c.config.menu.toggleKey = n;
                c.configChanged = true;
            }
        ImGui::EndCombo();
    }
    if (ImGui::SliderFloat("UI-schaal", &c.config.menu.uiScale, 0.5f, 3.0f, "%.2f")) c.configChanged = true;
    ImGui::SeparatorText("Gameplay");
    if (ImGui::Checkbox("Trainer pauzeren tijdens missies", &c.config.gameplay.suspendDuringMissions)) c.configChanged = true;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Continue functies en commando's zijn uit zolang een missie actief is.");
    ImGui::SeparatorText("Logging");
    static const char* levels[] = {"debug", "info", "warn", "error", "off"};
    int lvl = 1;
    for (int i = 0; i < 5; ++i)
        if (c.config.logging.level == levels[i]) lvl = i;
    if (ImGui::Combo("Logniveau", &lvl, levels, 5)) {
        c.config.logging.level = levels[lvl];
        c.configChanged = true;
    }
    ImGui::TextDisabled("Instellingen worden automatisch opgeslagen in CustomTrainer/config.json.");
}

void pageDiagnostics(UiContext& c) {
    const GameSnapshot& s = *c.snapshot;
    if (ImGui::BeginTable("diag", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV)) {
        auto row = [](const char* k, const std::string& v) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(k);
            ImGui::TableNextColumn();
            ImGui::TextWrapped("%s", v.c_str());
        };
        row("Trainer versie", TRAINER_VERSION);
        row("Game build", c.buildSummary);
        row("Session guard", std::string(sessionStateName(s.session)) + " - " + s.sessionReason);
        row("Native bridge", "Script Hook V (officiele runtime) - in-game NOT TESTED");
        row("Renderer", c.renderer.state + (c.renderer.detail.empty() ? "" : " | " + c.renderer.detail));
        row("Renderer frames", std::to_string(c.renderer.framesRendered) + " gerenderd, " + std::to_string(c.renderer.framesSkipped) + " overgeslagen");
        row("Laatste rendererfout", c.renderer.lastError.empty() ? "-" : c.renderer.lastError);
        row("Command queue", std::to_string(c.queue->size()) + " / " + std::to_string(c.queue->capacity()) +
                                 (c.queue->accepting() ? " (accepteert)" : " (geblokkeerd)") +
                                 ", geweigerd: " + std::to_string(c.queue->droppedCount()));
        int enabled = 0;
        for (const auto& w : hud::HudManager::get().profile().widgets) enabled += w.enabled ? 1 : 0;
        row("HUD", std::string(c.config.hud.enabled ? "aan" : "uit") + ", profiel " + hud::HudManager::get().profile().name + ", " +
                       std::to_string(enabled) + " widgets actief");
        char fps[64];
        std::snprintf(fps, sizeof(fps), "%.1f FPS, %.2f ms (gemeten, gemiddelde over 30 frames)", c.fps, c.frameTimeMs);
        row("Performance", fps);
        row("Snapshot generatie", std::to_string(s.generation));
        ImGui::EndTable();
    }
    ImGui::SeparatorText("Laatste commando's");
    auto hist = c.queue->history();
    for (auto it = hist.rbegin(); it != hist.rend(); ++it)
        ImGui::BulletText("#%llu %s: %s %s", static_cast<unsigned long long>(it->id), commandTypeName(it->type),
                          commandStatusName(it->status), it->message.c_str());
}

void footer(UiContext& c) {
    ImGui::Separator();
    ImGui::BeginDisabled(c.snapshot->session != SessionState::StoryReady);
    ImGui::SetNextItemWidth(160.0f * c.config.menu.uiScale);
    if (ImGui::BeginCombo("##settingsProfiles", c.activeSettingsProfile.c_str())) {
        for (const auto& name : c.settingsProfileNames) {
            const bool active = name == c.activeSettingsProfile;
            if (ImGui::Selectable(name.c_str(), active) && !active)
                c.settingsProfileAction.emplace(name, false);
            if (active) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Instellingenprofiel wisselen");
    ImGui::SameLine();
    if (ImGui::Button("Profiel opslaan"))
        c.settingsProfileAction.emplace(c.activeSettingsProfile, true);
    ImGui::SameLine();
    if (ImGui::Button("Opslaan als...")) {
        M().settingsProfileName[0] = '\0';
        ImGui::OpenPopup("Nieuw instellingenprofiel");
    }
    if (ImGui::BeginPopup("Nieuw instellingenprofiel")) {
        auto& name = M().settingsProfileName;
        ImGui::InputTextWithHint("##settingsProfileName", "Profielnaam", name, sizeof(name));
        const bool exists = std::find(c.settingsProfileNames.begin(), c.settingsProfileNames.end(), name) !=
                            c.settingsProfileNames.end();
        if (exists) ImGui::TextDisabled("Deze profielnaam bestaat al");
        ImGui::BeginDisabled(exists || !hud::isSafeProfileName(name) ||
                             std::string_view(name).find_first_not_of(' ') == std::string_view::npos);
        if (ImGui::Button("Opslaan")) {
            c.settingsProfileAction.emplace(name, true);
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndDisabled();
        ImGui::EndPopup();
    }
    ImGui::EndDisabled();
    ImGui::TextDisabled("%s", c.settingsProfileStatus.c_str());
    const MenuState& m = M();
    std::string last = "-";
    ImVec4 col{0.75f, 0.77f, 0.80f, 1};
    if (!m.lastRejected.empty()) {
        last = m.lastRejected;
        col = {0.95f, 0.45f, 0.45f, 1};
    } else if (m.lastCmd) {
        if (auto r = c.queue->result(m.lastCmd)) {
            last = std::string(commandTypeName(r->type)) + ": " + commandStatusName(r->status) + (r->message.empty() ? "" : " - " + r->message);
            if (r->status == CommandStatus::Success) col = {0.45f, 0.85f, 0.55f, 1};
            else if (r->status == CommandStatus::Failed || r->status == CommandStatus::Cancelled) col = {0.95f, 0.45f, 0.45f, 1};
            else col = {0.95f, 0.75f, 0.35f, 1};
        }
    }
    ImGui::TextColored(col, "Laatste actie: %s", last.c_str());
    ImGui::TextDisabled("%s: sluiten    HUD: %s    Build: %s", c.config.menu.toggleKey.c_str(), c.config.hud.enabled ? "ON" : "OFF",
                        c.buildSummary.c_str());
}

} // namespace

void drawTrainerMenu(UiContext& c) {
    MenuState& m = M();
    const float scale = c.config.menu.uiScale;
    const bool switched = !m.displayedSettingsProfile.empty() && m.displayedSettingsProfile != c.activeSettingsProfile;
    m.displayedSettingsProfile = c.activeSettingsProfile;
    ImGui::SetNextWindowSize({std::min(c.config.menu.width * scale, c.viewportW * 0.95f), std::min(c.config.menu.height * scale, c.viewportH * 0.95f)},
                             switched ? ImGuiCond_Always : ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos({c.viewportW * 0.5f, c.viewportH * 0.5f}, ImGuiCond_FirstUseEver, {0.5f, 0.5f});
    bool open = true;
    if (!ImGui::Begin("mvleest-code trainer###CustomTrainer", &open, ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        if (!open) c.menuOpen = false;
        return;
    }
    if (!open) c.menuOpen = false;

    const float footerH = ImGui::GetFrameHeightWithSpacing() * 4.2f;
    const int columns = ImGui::GetContentRegionAvail().x >= 630.0f * scale ? 5 : 3;
    if (ImGui::BeginTable("navigation", columns, ImGuiTableFlags_SizingStretchSame)) {
        for (int i = 0; i < static_cast<int>(Page::Count); ++i) {
            ImGui::TableNextColumn();
            const bool selected = m.page == static_cast<Page>(i);
            if (ImGui::Selectable(kPageNames[i], selected, ImGuiSelectableFlags_None,
                                  {0, ImGui::GetFrameHeight()})) m.page = static_cast<Page>(i);
        }
        ImGui::EndTable();
    }
    ImGui::BeginChild("page", {0, -footerH}, ImGuiChildFlags_Borders);

    const bool ready = gameplayReady(c);
    const bool gameplayPage = m.page != Page::Dashboard && m.page != Page::HudEditor && m.page != Page::Settings && m.page != Page::Diagnostics;
    if (gameplayPage && !ready) {
        ImGui::TextColored({0.95f, 0.75f, 0.35f, 1}, "Niet beschikbaar: %s", c.snapshot->sessionReason.c_str());
        ImGui::Separator();
    }
    ImGui::BeginDisabled(gameplayPage && !ready);
    switch (m.page) {
    case Page::Dashboard: pageDashboard(c); break;
    case Page::Player: pagePlayer(c); break;
    case Page::Money: pageMoney(c); break;
    case Page::Weapons: pageWeapons(c); break;
    case Page::Vehicles: pageVehicles(c); break;
    case Page::Teleport: pageTeleport(c); break;
    case Page::World: pageWorld(c); break;
    case Page::HudEditor: hud::HudEditor::get().drawPanel(c); break;
    case Page::Settings: pageSettings(c); break;
    case Page::Diagnostics: pageDiagnostics(c); break;
    default: break;
    }
    ImGui::EndDisabled();
    ImGui::EndChild();
    footer(c);
    // persist window size
    const ImVec2 sz = ImGui::GetWindowSize();
    const int w = static_cast<int>(sz.x / scale), h = static_cast<int>(sz.y / scale);
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) && (w != c.config.menu.width || h != c.config.menu.height) && w >= 400 && h >= 300) {
        c.config.menu.width = w;
        c.config.menu.height = h;
        c.configChanged = true;
    }
    ImGui::End();
}

} // namespace trainer::ui
