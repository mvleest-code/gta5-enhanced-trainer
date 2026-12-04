#include "core/MoneyMath.hpp"

namespace trainer::money {

Result apply(Op op, std::int64_t current, std::int64_t amount, std::int64_t maxBalance) {
    if (maxBalance < 0 || maxBalance > kInt32Max) return {current, Error::InvalidLimit};
    if (current < 0 || current > kInt32Max) return {current, Error::InvalidCurrent};
    if (amount < 0) return {current, Error::NegativeAmount};
    if (amount > kInt32Max) return {current, Error::ExceedsLimit};

    std::int64_t next = 0;
    switch (op) {
    case Op::Set: next = amount; break;
    case Op::Add: next = current + amount; break;          // both <= 2^31, no int64 overflow
    case Op::Subtract: next = current - amount; break;
    }
    if (next < 0) return {current, Error::BelowZero};
    if (next > maxBalance) return {current, Error::ExceedsLimit};
    return {next, Error::None};
}

bool needsConfirmation(Op op, std::int64_t current, std::int64_t newBalance) {
    const std::int64_t delta = newBalance > current ? newBalance - current : current - newBalance;
    return op == Op::Set || delta >= kConfirmThreshold;
}

std::string_view errorText(Error e) {
    switch (e) {
    case Error::None: return "OK";
    case Error::NegativeAmount: return "Bedrag mag niet negatief zijn";
    case Error::ExceedsLimit: return "Resultaat boven de maximale limiet";
    case Error::BelowZero: return "Saldo zou onder nul komen";
    case Error::InvalidCurrent: return "Huidig saldo ongeldig";
    case Error::InvalidLimit: return "Ongeldige limiet";
    }
    return "Onbekende fout";
}

std::optional<std::int64_t> parseAmount(std::string_view text) {
    std::int64_t value = 0;
    int digits = 0;
    for (char c : text) {
        if (c >= '0' && c <= '9') {
            value = value * 10 + (c - '0');
            if (++digits > 10 || value > kInt32Max) return std::nullopt;
        } else if (c == '.' || c == ',' || c == ' ' || c == '_' || c == '$' || c == '\'') {
            continue; // thousands separators / currency sign
        } else {
            return std::nullopt;
        }
    }
    if (digits == 0) return std::nullopt;
    return value;
}

} // namespace trainer::money
