#pragma once
#include <string>

namespace trainer {

struct BuildInfo {
    std::string exeName;       // e.g. GTA5_Enhanced.exe
    std::string fileVersion;   // e.g. 1.0.1158.16 (from the PE version resource)
    bool isEnhanced = false;   // exe name identifies the Enhanced edition
    int shvGameVersion = -1;   // getGameVersion() as raw int; -1 = unknown to Script Hook V
    bool testedBuild = false;  // listed in kTestedBuilds (real in-game test performed)
    bool supported = false;    // Enhanced + recognised by Script Hook V
    std::string summary() const;
};

// Builds on which the trainer has passed the manual acceptance tests.
// Empty until a real in-game test has been recorded in docs/TEST_PLAN.md.
inline constexpr const char* kTestedBuilds[] = {""};

BuildInfo detectBuild(); // game thread (calls getGameVersion)

} // namespace trainer
