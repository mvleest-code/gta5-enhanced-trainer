#pragma once
#include <cstdint>
#include <optional>

namespace trainer::teleport {

// GTA V's playable map lies roughly within +-8000 on X/Y; Z between -200 and 2700.
inline constexpr float kMaxXY = 10000.0f;
inline constexpr float kMinZ = -500.0f;
inline constexpr float kMaxZ = 3000.0f;

bool isFiniteCoord(float x, float y, float z);
bool isWithinWorld(float x, float y, float z);

// State machine for a teleport that waits for collision and ground height,
// driven by the game thread once per tick. Pure logic: the caller performs the
// natives and feeds the results back.
class GroundProbe {
public:
    enum class Phase { Idle, Probing, Done, Failed };

    // Ground is probed from high Z downwards over several frames.
    void start(float x, float y, std::uint32_t nowMs, std::uint32_t timeoutMs = 5000);
    // Z to request collision / probe at in this tick.
    float currentProbeZ() const { return probeZ_; }
    // Feed the result of GET_GROUND_Z_FOR_3D_COORD for this tick.
    void feed(bool found, float groundZ, std::uint32_t nowMs);
    Phase phase() const { return phase_; }
    std::optional<float> resultZ() const { return result_; }
    void reset() { *this = GroundProbe{}; }

private:
    Phase phase_ = Phase::Idle;
    float probeZ_ = 0.0f;
    std::uint32_t startMs_ = 0;
    std::uint32_t timeoutMs_ = 0;
    std::optional<float> result_;
};

} // namespace trainer::teleport
