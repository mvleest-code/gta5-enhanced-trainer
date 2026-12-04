#include <doctest/doctest.h>

#include "core/Config.hpp"

#include <filesystem>
#include <fstream>

using namespace trainer;
namespace fs = std::filesystem;

namespace {
fs::path tempDir(const char* name) {
    fs::path p = fs::temp_directory_path() / "customtrainer_tests" / name;
    fs::remove_all(p);
    fs::create_directories(p);
    return p;
}
} // namespace

TEST_CASE("config: defaults round-trip") {
    TrainerConfig c;
    auto r = parseConfig(serializeConfig(c));
    CHECK(r.parsedOk);
    CHECK(r.warnings.empty());
    CHECK(r.config.menu.toggleKey == "INSERT");
    CHECK(r.config.menu.width == 900);
    CHECK_FALSE(r.config.hud.enabled);
}

TEST_CASE("config: corrupt JSON gives defaults") {
    auto r = parseConfig("{ this is not json");
    CHECK_FALSE(r.parsedOk);
    CHECK(r.config.menu.toggleKey == "INSERT");
    CHECK_FALSE(r.warnings.empty());
    CHECK_FALSE(parseConfig("[1,2,3]").parsedOk);
}

TEST_CASE("config: wrong types and ranges fall back per field") {
    auto r = parseConfig(R"({"menu":{"toggleKey":"Q","width":"wide","height":99999,"uiScale":1.5},
                            "hud":{"enabled":"yes","profile":"../../evil"},
                            "logging":{"level":"loud","maxFiles":0}})");
    CHECK(r.parsedOk);
    CHECK(r.config.menu.toggleKey == "INSERT");
    CHECK(r.config.menu.width == 900);
    CHECK(r.config.menu.height == 600);
    CHECK(r.config.menu.uiScale == doctest::Approx(1.5f));
    CHECK_FALSE(r.config.hud.enabled);
    CHECK(r.config.hud.profile == "Default");
    CHECK(r.config.logging.level == "info");
    CHECK(r.config.logging.maxFiles == 3);
    CHECK(r.warnings.size() >= 6);
}

TEST_CASE("config: hotkey names") {
    CHECK(hotkeyNameToVk("INSERT") == 0x2D);
    CHECK(hotkeyNameToVk("insert") == 0x2D);
    CHECK(hotkeyNameToVk("F8") == 0x77);
    CHECK_FALSE(hotkeyNameToVk("A"));
    CHECK_FALSE(hotkeyNameToVk(""));
}

TEST_CASE("config: atomic save and corrupt file preservation") {
    const fs::path dir = tempDir("config");
    const fs::path file = dir / "config.json";

    auto first = loadConfigFile(file); // missing -> defaults written
    CHECK(first.parsedOk);
    CHECK(fs::exists(file));

    TrainerConfig c;
    c.hud.enabled = true;
    c.menu.toggleKey = "F7";
    REQUIRE(saveConfigFile(file, c));
    CHECK_FALSE(fs::exists(dir / "config.json.tmp"));
    auto loaded = loadConfigFile(file);
    CHECK(loaded.config.hud.enabled);
    CHECK(loaded.config.menu.toggleKey == "F7");

    { std::ofstream(file, std::ios::trunc) << "{broken"; }
    auto corrupt = loadConfigFile(file);
    CHECK_FALSE(corrupt.parsedOk);
    CHECK(corrupt.config.menu.toggleKey == "INSERT");
    int backups = 0;
    for (auto& e : fs::directory_iterator(dir))
        if (e.path().filename().string().starts_with("config.json.corrupt-")) ++backups;
    CHECK(backups == 1);
}
