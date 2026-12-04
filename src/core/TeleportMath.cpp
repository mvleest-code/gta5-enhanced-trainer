#include "core/TeleportMath.hpp"

#include <cmath>

namespace trainer::teleport {

namespace {
constexpr float kProbeStart = 1000.0f;
constexpr float kProbeStep = 100.0f;
constexpr float kProbeEnd = -100.0f;
} // namespace

bool isFiniteCoord(float x, float y, float z) { return std::isfinite(x) && std::isfinite(y) && std::isfinite(z); }

bool isWithinWorld(float x, float y, float z) {
    return isFiniteCoord(x, y, z) && std::fabs(x) <= kMaxXY && std::fabs(y) <= kMaxXY && z >= kMinZ && z <= kMaxZ;
}

void GroundProbe::start(float /*x*/, float /*y*/, std::uint32_t nowMs, std::uint32_t timeoutMs) {
    phase_ = Phase::Probing;
    probeZ_ = kProbeStart;
    startMs_ = nowMs;
    timeoutMs_ = timeoutMs;
    result_.reset();
}

void GroundProbe::feed(bool found, float groundZ, std::uint32_t nowMs) {
    if (phase_ != Phase::Probing) return;
    if (found && std::isfinite(groundZ) && groundZ > kMinZ && groundZ < kMaxZ) {
        result_ = groundZ;
        phase_ = Phase::Done;
        return;
    }
    if (nowMs - startMs_ >= timeoutMs_) {
        phase_ = Phase::Failed;
        return;
    }
    // Collision streams in over a few frames: sweep downward, then restart from the top.
    probeZ_ -= kProbeStep;
    if (probeZ_ < kProbeEnd) probeZ_ = kProbeStart;
}

} // namespace trainer::teleport
