#pragma once
#include <cstdint>
#include <string_view>

namespace trainer {

// Jenkins one-at-a-time hash with ASCII lower-casing, as used by GTA V for
// model and stat names (equivalent to the GET_HASH_KEY native).
constexpr std::uint32_t joaat(std::string_view s) {
    std::uint32_t h = 0;
    for (char ch : s) {
        unsigned char c = static_cast<unsigned char>(ch);
        if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c + ('a' - 'A'));
        h += c;
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

std::uint32_t joaatRuntime(std::string_view s); // non-constexpr entry point for tests/tools

} // namespace trainer
