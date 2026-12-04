#include <doctest/doctest.h>

#include "core/Joaat.hpp"
#include "game/Characters.hpp"

using namespace trainer;

TEST_CASE("joaat: known GTA V model hashes") {
    // Widely documented model hashes (e.g. NativeDB / ScriptHookVDotNet enums).
    CHECK(joaatRuntime("adder") == 0xB779A091u);
    CHECK(joaatRuntime("player_zero") == 0x0D7114C9u);
    CHECK(joaatRuntime("player_one") == 0x9B22DBAFu);
    CHECK(joaatRuntime("player_two") == 0x9B810FA2u);
}

TEST_CASE("joaat: case-insensitive") {
    CHECK(joaatRuntime("ADDER") == joaatRuntime("adder"));
    CHECK(joaatRuntime("SP0_TOTAL_CASH") == joaatRuntime("sp0_total_cash"));
}

TEST_CASE("characters: model mapping") {
    CHECK(characters::fromModelHash(0x0D7114C9u) == Character::Michael);
    CHECK(characters::fromModelHash(0x9B22DBAFu) == Character::Franklin);
    CHECK(characters::fromModelHash(0x9B810FA2u) == Character::Trevor);
    CHECK(characters::fromModelHash(0xB779A091u) == Character::Unknown);
    CHECK_FALSE(characters::cashStatHash(Character::Unknown));
    CHECK(characters::cashStatHash(Character::Michael) == joaat("SP0_TOTAL_CASH"));
}
