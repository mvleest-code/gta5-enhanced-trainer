#include "game/Characters.hpp"

#include "core/Joaat.hpp"

namespace trainer::characters {

namespace {
constexpr std::uint32_t kMichael = joaat("player_zero");
constexpr std::uint32_t kFranklin = joaat("player_one");
constexpr std::uint32_t kTrevor = joaat("player_two");
} // namespace

Character fromModelHash(std::uint32_t h) {
    if (h == kMichael) return Character::Michael;
    if (h == kFranklin) return Character::Franklin;
    if (h == kTrevor) return Character::Trevor;
    return Character::Unknown;
}

std::uint32_t modelHash(Character c) {
    switch (c) {
    case Character::Michael: return kMichael;
    case Character::Franklin: return kFranklin;
    case Character::Trevor: return kTrevor;
    default: return 0;
    }
}

const char* cashStatName(Character c) {
    switch (c) {
    case Character::Michael: return "SP0_TOTAL_CASH";
    case Character::Franklin: return "SP1_TOTAL_CASH";
    case Character::Trevor: return "SP2_TOTAL_CASH";
    default: return nullptr;
    }
}

std::optional<std::uint32_t> cashStatHash(Character c) {
    const char* name = cashStatName(c);
    if (!name) return std::nullopt;
    return joaat(name);
}

} // namespace trainer::characters
