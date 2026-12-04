#pragma once
#include "core/GameSnapshot.hpp"

#include <cstdint>
#include <optional>

namespace trainer::characters {

// Story protagonists by ped model name: player_zero / player_one / player_two.
Character fromModelHash(std::uint32_t modelHash);
std::uint32_t modelHash(Character c);

// Candidate single-player cash stats (SP0/SP1/SP2_TOTAL_CASH), hashed with joaat.
// Mapping must be verified in-game (see docs/NATIVE_MAP.md).
std::optional<std::uint32_t> cashStatHash(Character c);
const char* cashStatName(Character c);

} // namespace trainer::characters
