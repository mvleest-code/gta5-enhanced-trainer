#pragma once
#include <cstdint>
#include <string>

namespace trainer {

struct RendererStatus {
    std::string state = "not installed";  // human readable
    std::string detail;
    std::string lastError;
    bool active = false;
    std::uint64_t framesRendered = 0;
    std::uint64_t framesSkipped = 0;
};

} // namespace trainer
