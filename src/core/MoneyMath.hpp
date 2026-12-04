#pragma once
#include <cstdint>
#include <optional>
#include <string_view>

namespace trainer::money {

// Technical upper bound of the int32 cash stat. NOT a verified in-game limit.
inline constexpr std::int64_t kInt32Max = 2'147'483'647;

enum class Op { Set, Add, Subtract };

enum class Error {
    None,
    NegativeAmount,
    ExceedsLimit,     // result would be above the configured maximum
    BelowZero,        // subtract would go below zero
    InvalidCurrent,   // current balance outside [0, max]
    InvalidLimit,
};

struct Result {
    std::int64_t newBalance = 0;
    Error error = Error::None;
    bool ok() const { return error == Error::None; }
};

// Pure arithmetic in int64; never wraps. `maxBalance` must be in [0, kInt32Max].
Result apply(Op op, std::int64_t current, std::int64_t amount, std::int64_t maxBalance = kInt32Max);

// Changes this large (absolute delta) require explicit confirmation in the UI.
inline constexpr std::int64_t kConfirmThreshold = 10'000'000;
bool needsConfirmation(Op op, std::int64_t current, std::int64_t newBalance);

std::string_view errorText(Error e);

// Parses a user-typed amount ("1.000.000", "1,000,000", "1000000", "$ 50 000").
// Rejects signs, decimals, letters and values > kInt32Max.
std::optional<std::int64_t> parseAmount(std::string_view text);

} // namespace trainer::money
