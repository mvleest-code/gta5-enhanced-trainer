#include "core/Catalog.hpp"
#include "core/Joaat.hpp"

#include <algorithm>
#include <array>

namespace trainer::catalog {
namespace {

constexpr std::array kWeapons = {
    WeaponEntry{"Knife", "WEAPON_KNIFE"}, WeaponEntry{"Nightstick", "WEAPON_NIGHTSTICK"},
    WeaponEntry{"Hammer", "WEAPON_HAMMER"}, WeaponEntry{"Baseball Bat", "WEAPON_BAT"},
    WeaponEntry{"Crowbar", "WEAPON_CROWBAR"}, WeaponEntry{"Golf Club", "WEAPON_GOLFCLUB"},
    WeaponEntry{"Antique Cavalry Dagger", "WEAPON_DAGGER"}, WeaponEntry{"Bottle", "WEAPON_BOTTLE"},
    WeaponEntry{"Hatchet", "WEAPON_HATCHET"}, WeaponEntry{"Knuckle Duster", "WEAPON_KNUCKLE"},
    WeaponEntry{"Machete", "WEAPON_MACHETE"}, WeaponEntry{"Flashlight", "WEAPON_FLASHLIGHT"},
    WeaponEntry{"Pistol", "WEAPON_PISTOL"}, WeaponEntry{"Combat Pistol", "WEAPON_COMBATPISTOL"},
    WeaponEntry{"AP Pistol", "WEAPON_APPISTOL"}, WeaponEntry{"Pistol .50", "WEAPON_PISTOL50"},
    WeaponEntry{"SNS Pistol", "WEAPON_SNSPISTOL"}, WeaponEntry{"Heavy Pistol", "WEAPON_HEAVYPISTOL"},
    WeaponEntry{"Vintage Pistol", "WEAPON_VINTAGEPISTOL"}, WeaponEntry{"Marksman Pistol", "WEAPON_MARKSMANPISTOL"},
    WeaponEntry{"Stun Gun", "WEAPON_STUNGUN"}, WeaponEntry{"Micro SMG", "WEAPON_MICROSMG"},
    WeaponEntry{"SMG", "WEAPON_SMG"}, WeaponEntry{"Assault SMG", "WEAPON_ASSAULTSMG"},
    WeaponEntry{"Combat PDW", "WEAPON_COMBATPDW"}, WeaponEntry{"Machine Pistol", "WEAPON_MACHINEPISTOL"},
    WeaponEntry{"Assault Rifle", "WEAPON_ASSAULTRIFLE"}, WeaponEntry{"Carbine Rifle", "WEAPON_CARBINERIFLE"},
    WeaponEntry{"Advanced Rifle", "WEAPON_ADVANCEDRIFLE"}, WeaponEntry{"Bullpup Rifle", "WEAPON_BULLPUPRIFLE"},
    WeaponEntry{"Special Carbine", "WEAPON_SPECIALCARBINE"}, WeaponEntry{"MG", "WEAPON_MG"},
    WeaponEntry{"Gusenberg Sweeper", "WEAPON_GUSENBERG"},
    WeaponEntry{"Combat MG", "WEAPON_COMBATMG"}, WeaponEntry{"Pump Shotgun", "WEAPON_PUMPSHOTGUN"},
    WeaponEntry{"Sawed-Off Shotgun", "WEAPON_SAWNOFFSHOTGUN"}, WeaponEntry{"Assault Shotgun", "WEAPON_ASSAULTSHOTGUN"},
    WeaponEntry{"Bullpup Shotgun", "WEAPON_BULLPUPSHOTGUN"}, WeaponEntry{"Heavy Shotgun", "WEAPON_HEAVYSHOTGUN"},
    WeaponEntry{"Musket", "WEAPON_MUSKET"}, WeaponEntry{"Sniper Rifle", "WEAPON_SNIPERRIFLE"},
    WeaponEntry{"Marksman Rifle", "WEAPON_MARKSMANRIFLE"},
    WeaponEntry{"Heavy Sniper", "WEAPON_HEAVYSNIPER"}, WeaponEntry{"Grenade Launcher", "WEAPON_GRENADELAUNCHER"},
    WeaponEntry{"RPG", "WEAPON_RPG"}, WeaponEntry{"Minigun", "WEAPON_MINIGUN"},
    WeaponEntry{"Railgun", "WEAPON_RAILGUN"}, WeaponEntry{"Homing Launcher", "WEAPON_HOMINGLAUNCHER"},
    WeaponEntry{"Firework Launcher", "WEAPON_FIREWORK"},
    WeaponEntry{"Grenade", "WEAPON_GRENADE"}, WeaponEntry{"Sticky Bomb", "WEAPON_STICKYBOMB"},
    WeaponEntry{"Tear Gas", "WEAPON_SMOKEGRENADE"}, WeaponEntry{"Molotov", "WEAPON_MOLOTOV"},
    WeaponEntry{"Proximity Mine", "WEAPON_PROXMINE"}, WeaponEntry{"Ball", "WEAPON_BALL"},
    WeaponEntry{"Jerry Can", "WEAPON_PETROLCAN"},
};

constexpr WeaponUpgrade kWeaponUpgrades[] = {
#include "core/WeaponUpgradeCatalog.inc"
};

constexpr VehicleEntry kVehicles[] = {
#include "core/VehicleCatalog.inc"
};

constexpr std::array kLocations = {
    LocationEntry{"Michael's house", -852.4f, 160.0f, 65.6f},
    LocationEntry{"Franklin's house (Vinewood Hills)", 7.9f, 548.1f, 175.5f},
    LocationEntry{"Trevor's trailer", 1985.7f, 3812.2f, 32.2f},
    LocationEntry{"Clinton Residence", -14.1f, -1440.8f, 31.1f},
    LocationEntry{"Floyd's apartment", -1150.7f, -1520.7f, 10.6f},
    LocationEntry{"Legion Square", 195.2f, -933.8f, 30.7f},
    LocationEntry{"LS International Airport", -1336.0f, -3044.0f, 13.9f},
    LocationEntry{"Del Perro Pier", -1850.1f, -1231.7f, 13.0f},
    LocationEntry{"Vinewood sign", 711.4f, 1198.1f, 348.5f},
    LocationEntry{"Sandy Shores Airfield", 1747.0f, 3273.7f, 41.1f},
    LocationEntry{"Paleto Bay", -275.5f, 6635.8f, 7.5f},
    LocationEntry{"Mount Chiliad summit", 501.8f, 5604.5f, 797.9f},
};

constexpr std::array kStripClubs = {
    LocationEntry{"Vanilla Unicorn - Strawberry", 130.0f, -1298.7f, 29.3f},
    // Approximate map pin: https://ragerly.com/en/gta-v/locations/hornbills-live-show-eclipse-blvd-vinewood-l86
    LocationEntry{"Hornbills - West Vinewood (buitenkant)", -379.0f, 202.1f, 0.0f},
    LocationEntry{"The Hen House - Paleto Bay (buitenkant)", -241.2f, 6241.5f, 0.0f},
};

// Approximate outdoor landing points near the shop entrances.
// Shop locations: https://gtatools.net/tools/maps/business-location-db
// Door positions: https://gist.github.com/Micky5991/d11269fe5b0849b0eb3132920ac0ba8b
constexpr std::array kAmmuNationLocations = {
    LocationEntry{"Ammu-Nation - Chumash", -3161.0f, 1081.0f, 20.8f},
    LocationEntry{"Ammu-Nation - Cypress Flats (schietbaan)", 812.0f, -2144.0f, 29.6f},
    LocationEntry{"Ammu-Nation - Hawick", 240.0f, -44.0f, 69.9f},
    LocationEntry{"Ammu-Nation - La Mesa", 844.0f, -1020.0f, 28.1f},
    LocationEntry{"Ammu-Nation - Little Seoul", -664.0f, -949.0f, 21.8f},
    LocationEntry{"Ammu-Nation - Morningwood", -1308.0f, -386.0f, 36.7f},
    LocationEntry{"Ammu-Nation - Paleto Bay", -320.0f, 6076.0f, 31.4f},
    LocationEntry{"Ammu-Nation - Pillbox Hill (schietbaan)", 16.0f, -1119.0f, 29.8f},
    LocationEntry{"Ammu-Nation - Sandy Shores", 1702.0f, 3754.0f, 34.4f},
    LocationEntry{"Ammu-Nation - Tataviam Mountains", 2570.0f, 306.0f, 108.6f},
    LocationEntry{"Ammu-Nation - Zancudo River", -1109.0f, 2687.0f, 18.5f},
};

// Approximate map markers. Teleport probes the ground and has no fallback Z.
constexpr std::array kProperties = {
    PropertyEntry{"Car Scrapyard", 1470.5f, -2133.3f, "Alle drie"},
    PropertyEntry{"Doppler Cinema", 347.5f, 180.2f, "Michael"},
    PropertyEntry{"Downtown Cab Co.", 887.2f, -171.1f, "Franklin"},
    PropertyEntry{"Grove Street Garage", -31.9f, -1854.6f, "Franklin"},
    PropertyEntry{"Hookies", -2103.4f, 4258.8f, "Franklin / Michael"},
    PropertyEntry{"Los Santos Customs (Route 68)", 1155.4f, 2640.9f, "Franklin"},
    PropertyEntry{"Los Santos Golf Club", -1322.8f, -29.4f, "Alle drie"},
    PropertyEntry{"Los Santos International Hangar", -939.0f, -2767.8f, "Franklin / Michael"},
    PropertyEntry{"McKenzie Field Hangar", 2072.3f, 4778.8f, "Trevor"},
    PropertyEntry{"Pillbox Hill Garage", -169.3f, -1174.8f, "Trevor"},
    PropertyEntry{"Pitchers", 221.1f, 316.1f, "Alle drie"},
    PropertyEntry{"Puerto del Sol Marina", -783.1f, -1344.8f, "Alle drie"},
    PropertyEntry{"Smoke on the Water", -1112.3f, -1603.1f, "Franklin"},
    PropertyEntry{"Sonar Collections Dock", -1512.5f, 5183.3f, "Alle drie"},
    PropertyEntry{"Ten Cent Theater", 380.2f, -717.1f, "Michael"},
    PropertyEntry{"Tequi-la-la", -546.5f, 284.4f, "Alle drie"},
    PropertyEntry{"The Hen House", -241.2f, 6241.5f, "Alle drie"},
    PropertyEntry{"Tivoli Cinema", -1329.3f, -260.6f, "Michael"},
    PropertyEntry{"Towing Impound", 412.9f, -1664.3f, "Franklin"},
    PropertyEntry{"Vespucci Helipad", -705.7f, -1475.1f, "Franklin / Michael"},
    PropertyEntry{"Vinewood Garage", -40.6f, 55.5f, "Michael"},
};

constexpr std::array kWeather = {
    WeatherEntry{"Extra sunny", "EXTRASUNNY"}, WeatherEntry{"Clear", "CLEAR"},
    WeatherEntry{"Clouds", "CLOUDS"}, WeatherEntry{"Smog", "SMOG"},
    WeatherEntry{"Foggy", "FOGGY"}, WeatherEntry{"Overcast", "OVERCAST"},
    WeatherEntry{"Rain", "RAIN"}, WeatherEntry{"Thunder", "THUNDER"},
    WeatherEntry{"Clearing", "CLEARING"}, WeatherEntry{"Neutral", "NEUTRAL"},
    WeatherEntry{"Snow", "SNOW"}, WeatherEntry{"Blizzard", "BLIZZARD"},
    WeatherEntry{"Light snow", "SNOWLIGHT"}, WeatherEntry{"Christmas", "XMAS"},
    WeatherEntry{"Halloween", "HALLOWEEN"},
};

} // namespace

std::span<const WeaponEntry> weapons() { return kWeapons; }
std::span<const WeaponUpgrade> weaponUpgrades() { return kWeaponUpgrades; }
std::span<const WeaponUpgrade> weaponUpgrades(std::uint32_t weapon) {
    const auto matches = [weapon](const WeaponUpgrade& upgrade) { return upgrade.weapon == weapon; };
    const auto first = std::find_if(std::begin(kWeaponUpgrades), std::end(kWeaponUpgrades), matches);
    const auto last = std::find_if_not(first, std::end(kWeaponUpgrades), matches);
    return {first, last};
}
std::span<const VehicleEntry> vehicles() { return kVehicles; }
std::span<const LocationEntry> locations() { return kLocations; }
std::span<const LocationEntry> ammuNationLocations() { return kAmmuNationLocations; }
std::span<const LocationEntry> stripClubs() { return kStripClubs; }
std::span<const PropertyEntry> properties() { return kProperties; }
std::span<const WeatherEntry> weatherTypes() { return kWeather; }

bool isKnownWeatherName(std::string_view name) {
    return std::any_of(kWeather.begin(), kWeather.end(), [&](const WeatherEntry& w) { return w.name == name; });
}

bool isValidModelName(std::string_view name) {
    if (name.empty() || name.size() > 32) return false;
    return std::all_of(name.begin(), name.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
    });
}

} // namespace trainer::catalog
