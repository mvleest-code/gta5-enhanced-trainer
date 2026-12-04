#include <doctest/doctest.h>

#include "core/MoneyMath.hpp"

using namespace trainer::money;

TEST_CASE("money: add/subtract/set basics") {
    CHECK(apply(Op::Add, 100, 50).newBalance == 150);
    CHECK(apply(Op::Subtract, 100, 50).newBalance == 50);
    CHECK(apply(Op::Set, 100, 5).newBalance == 5);
    CHECK(apply(Op::Add, 0, 0).ok());
    CHECK(apply(Op::Set, 123, 0).newBalance == 0);
}

TEST_CASE("money: rejects negative and invalid input") {
    CHECK(apply(Op::Add, 100, -1).error == Error::NegativeAmount);
    CHECK(apply(Op::Add, -5, 1).error == Error::InvalidCurrent);
    CHECK(apply(Op::Add, kInt32Max + 1, 1).error == Error::InvalidCurrent);
    CHECK(apply(Op::Add, 0, 1, -1).error == Error::InvalidLimit);
    CHECK(apply(Op::Add, 0, 1, kInt32Max + 1).error == Error::InvalidLimit);
}

TEST_CASE("money: no wraparound at int32 bounds") {
    auto r = apply(Op::Add, kInt32Max, 1);
    CHECK(r.error == Error::ExceedsLimit);
    CHECK(r.newBalance == kInt32Max); // unchanged
    CHECK(apply(Op::Add, kInt32Max - 10, 10).newBalance == kInt32Max);
    CHECK(apply(Op::Set, 0, kInt32Max).ok());
    CHECK(apply(Op::Set, 0, kInt32Max + 1).error == Error::ExceedsLimit);
    CHECK(apply(Op::Subtract, 10, 11).error == Error::BelowZero);
    CHECK(apply(Op::Subtract, 10, 10).newBalance == 0);
}

TEST_CASE("money: custom lower limit") {
    CHECK(apply(Op::Add, 900, 100, 1000).ok());
    CHECK(apply(Op::Add, 900, 101, 1000).error == Error::ExceedsLimit);
}

TEST_CASE("money: confirmation policy") {
    CHECK(needsConfirmation(Op::Set, 10, 10));
    CHECK_FALSE(needsConfirmation(Op::Add, 0, 1'000'000));
    CHECK(needsConfirmation(Op::Add, 0, kConfirmThreshold));
    CHECK(needsConfirmation(Op::Subtract, kConfirmThreshold, 0));
}

TEST_CASE("money: parseAmount") {
    CHECK(parseAmount("1000000") == 1'000'000);
    CHECK(parseAmount("1.000.000") == 1'000'000);
    CHECK(parseAmount("1,000,000") == 1'000'000);
    CHECK(parseAmount("$ 50 000") == 50'000);
    CHECK(parseAmount("2147483647") == kInt32Max);
    CHECK_FALSE(parseAmount("2147483648"));
    CHECK_FALSE(parseAmount("99999999999999999999"));
    CHECK_FALSE(parseAmount("-5"));
    CHECK_FALSE(parseAmount("12a"));
    CHECK_FALSE(parseAmount(""));
    CHECK_FALSE(parseAmount("..."));
}
