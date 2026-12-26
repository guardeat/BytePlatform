#pragma once

#include <chrono>
#include <optional>

namespace bytee::platform {

// The time from frame to frame. Independent of Platform: call tick once per frame.
class FrameClock {
public:
    using Clock = std::chrono::steady_clock;

private:
    std::optional<Clock::time_point> last_; // none before the first tick
    float max_frame_seconds_;

public:
    // Longer frames (a breakpoint, loading, a window being dragged) count as `max_frame_seconds` (finite and positive,
    // asserted), so what follows them is not one huge step.
    explicit FrameClock(float max_frame_seconds = 0.1f) noexcept;

    // Seconds since the last tick, in [0, max_frame_seconds]; 0 for the first.
    [[nodiscard]] float tick() noexcept { return tick(Clock::now()); }
    // The same at a given time, for tests and replays.
    [[nodiscard]] float tick(Clock::time_point now) noexcept;
};

} // namespace bytee::platform
