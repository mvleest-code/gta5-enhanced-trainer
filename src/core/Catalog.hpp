#pragma once
#include <cstdint>
#include <span>
#include <string_view>

namespace trainer::catalog {

struct WeaponEntry { std::string_view label; std::string_view name; };
struct WeaponUpgrade {
    std::uint32_t weapon, component;
    const char* label;
    std::string_view slot;
    int autoPriority;
};
struct VehicleEntry { std::string_view label; std::string_view model; std::string_view category; std::string_view group; };
struct LocationEntry { std::string_view label; float x, y, z; };
struct PropertyEntry { const char* label; float x, y; const char* buyers; };
struct WeatherEntry { std::string_view label; std::string_view name; };

// Names only; every entry is validated at runtime (IS_WEAPON_VALID /
// IS_MODEL_IN_CDIMAGE + IS_MODEL_A_VEHICLE) before use.
std::span<const WeaponEntry> weapons();
std::span<const WeaponUpgrade> weaponUpgrades();
std::span<const WeaponUpgrade> weaponUpgrades(std::uint32_t weapon);
std::span<const VehicleEntry> vehicles();
// Approximate coordinates; the teleporter probes ground height before moving.
std::span<const LocationEntry> locations();
std::span<const LocationEntry> ammuNationLocations();
std::span<const LocationEntry> stripClubs();
std::span<const PropertyEntry> properties();
std::span<const WeatherEntry> weatherTypes();

bool isKnownWeatherName(std::string_view name);
// Model names may only contain [a-z0-9_] and be 1..32 chars (custom spawn input).
bool isValidModelName(std::string_view name);

} // namespace trainer::catalog
