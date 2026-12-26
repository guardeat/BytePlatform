#include <bytee/platform/config.hpp>
#include <bytee/platform/frame_clock.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace bytee::platform {

FrameClock::FrameClock(float max_frame_seconds) noexcept
    : max_frame_seconds_(max_frame_seconds) {
    BYTEE_PLATFORM_ASSERT(std::isfinite(max_frame_seconds) && max_frame_seconds > 0.0f,
                          "longest frame of {} s: must be finite and positive", max_frame_seconds);
}

float FrameClock::tick(Clock::time_point now) noexcept {
    const Clock::time_point from = std::exchange(last_, now).value_or(now);
    return std::clamp(std::chrono::duration<float>{now - from}.count(), 0.0f, max_frame_seconds_);
}

} // namespace bytee::platform
