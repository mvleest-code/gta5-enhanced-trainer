#include "core/Catalog.hpp"

#include <algorithm>
#include <array>

namespace trainer::catalog {
namespace {

constexpr std::array kWeapons = {
    WeaponEntry{"Knife", "WEAPON_KNIFE"}, WeaponEntry{"Nightstick", "WEAPON_NIGHTSTICK"},
    WeaponEntry{"Hammer", "WEAPON_HAMMER"}, WeaponEntry{"Baseball Bat", "WEAPON_BAT"},
    WeaponEntry{"Crowbar", "WEAPON_CROWBAR"}, WeaponEntry{"Golf Club", "WEAPON_GOLFCLUB"},
    WeaponEntry{"Pistol", "WEAPON_PISTOL"}, WeaponEntry{"Combat Pistol", "WEAPON_COMBATPISTOL"},
    WeaponEntry{"AP Pistol", "WEAPON_APPISTOL"}, WeaponEntry{"Pistol .50", "WEAPON_PISTOL50"},
    WeaponEntry{"Stun Gun", "WEAPON_STUNGUN"}, WeaponEntry{"Micro SMG", "WEAPON_MICROSMG"},
    WeaponEntry{"SMG", "WEAPON_SMG"}, WeaponEntry{"Assault SMG", "WEAPON_ASSAULTSMG"},
    WeaponEntry{"Assault Rifle", "WEAPON_ASSAULTRIFLE"}, WeaponEntry{"Carbine Rifle", "WEAPON_CARBINERIFLE"},
    WeaponEntry{"Advanced Rifle", "WEAPON_ADVANCEDRIFLE"}, WeaponEntry{"MG", "WEAPON_MG"},
    WeaponEntry{"Combat MG", "WEAPON_COMBATMG"}, WeaponEntry{"Pump Shotgun", "WEAPON_PUMPSHOTGUN"},
    WeaponEntry{"Sawed-Off Shotgun", "WEAPON_SAWNOFFSHOTGUN"}, WeaponEntry{"Assault Shotgun", "WEAPON_ASSAULTSHOTGUN"},
    WeaponEntry{"Bullpup Shotgun", "WEAPON_BULLPUPSHOTGUN"}, WeaponEntry{"Sniper Rifle", "WEAPON_SNIPERRIFLE"},
    WeaponEntry{"Heavy Sniper", "WEAPON_HEAVYSNIPER"}, WeaponEntry{"Grenade Launcher", "WEAPON_GRENADELAUNCHER"},
    WeaponEntry{"RPG", "WEAPON_RPG"}, WeaponEntry{"Minigun", "WEAPON_MINIGUN"},
    WeaponEntry{"Grenade", "WEAPON_GRENADE"}, WeaponEntry{"Sticky Bomb", "WEAPON_STICKYBOMB"},
    WeaponEntry{"Smoke Grenade", "WEAPON_SMOKEGRENADE"}, WeaponEntry{"Molotov", "WEAPON_MOLOTOV"},
    WeaponEntry{"Jerry Can", "WEAPON_PETROLCAN"}, WeaponEntry{"Flashlight", "WEAPON_FLASHLIGHT"},
};

constexpr std::array kVehicles = {
    VehicleEntry{"Adder", "adder", "Super"}, VehicleEntry{"Zentorno", "zentorno", "Super"},
    VehicleEntry{"T20", "t20", "Super"}, VehicleEntry{"Entity XF", "entityxf", "Super"},
    VehicleEntry{"Infernus", "infernus", "Super"}, VehicleEntry{"Turismo R", "turismor", "Super"},
    VehicleEntry{"Osiris", "osiris", "Super"}, VehicleEntry{"Banshee", "banshee", "Sports"},
    VehicleEntry{"Comet", "comet2", "Sports"}, VehicleEntry{"Elegy RH8", "elegy2", "Sports"},
    VehicleEntry{"Sultan", "sultan", "Sports"}, VehicleEntry{"Kuruma", "kuruma", "Sports"},
    VehicleEntry{"Buffalo", "buffalo", "Sports"}, VehicleEntry{"Dominator", "dominator", "Muscle"},
    VehicleEntry{"Gauntlet", "gauntlet", "Muscle"}, VehicleEntry{"Sandking XL", "sandking", "Off-road"},
    VehicleEntry{"Bodhi", "bodhi2", "Off-road"}, VehicleEntry{"Rebel", "rebel", "Off-road"},
    VehicleEntry{"Dune Buggy", "dune", "Off-road"}, VehicleEntry{"Blazer", "blazer", "Off-road"},
    VehicleEntry{"Sanchez", "sanchez", "Motorcycle"}, VehicleEntry{"Bati 801", "bati", "Motorcycle"},
    VehicleEntry{"Akuma", "akuma", "Motorcycle"}, VehicleEntry{"Hakuchou", "hakuchou", "Motorcycle"},
    VehicleEntry{"BMX", "bmx", "Cycle"}, VehicleEntry{"Police Cruiser", "police", "Emergency"},
    VehicleEntry{"Ambulance", "ambulance", "Emergency"}, VehicleEntry{"Fire Truck", "firetruk", "Emergency"},
    VehicleEntry{"Phantom", "phantom", "Commercial"}, VehicleEntry{"Bus", "bus", "Service"},
    VehicleEntry{"Rhino Tank", "rhino", "Military"}, VehicleEntry{"Buzzard", "buzzard", "Helicopter"},
    VehicleEntry{"Maverick", "maverick", "Helicopter"}, VehicleEntry{"Frogger", "frogger", "Helicopter"},
    VehicleEntry{"Luxor", "luxor", "Plane"}, VehicleEntry{"Shamal", "shamal", "Plane"},
    VehicleEntry{"Seashark", "seashark", "Boat"}, VehicleEntry{"Dinghy", "dinghy", "Boat"},
    VehicleEntry{"Jetmax", "jetmax", "Boat"},
};

constexpr std::array kLocations = {
    LocationEntry{"Michael's house", -852.4f, 160.0f, 65.6f},
    LocationEntry{"Franklin's house (Vinewood Hills)", 7.9f, 548.1f, 175.5f},
    LocationEntry{"Trevor's trailer", 1985.7f, 3812.2f, 32.2f},
    LocationEntry{"Legion Square", 195.2f, -933.8f, 30.7f},
    LocationEntry{"LS International Airport", -1336.0f, -3044.0f, 13.9f},
    LocationEntry{"Del Perro Pier", -1850.1f, -1231.7f, 13.0f},
    LocationEntry{"Vinewood sign", 711.4f, 1198.1f, 348.5f},
    LocationEntry{"Sandy Shores Airfield", 1747.0f, 3273.7f, 41.1f},
    LocationEntry{"Paleto Bay", -275.5f, 6635.8f, 7.5f},
    LocationEntry{"Mount Chiliad summit", 501.8f, 5604.5f, 797.9f},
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
std::span<const VehicleEntry> vehicles() { return kVehicles; }
std::span<const LocationEntry> locations() { return kLocations; }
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
