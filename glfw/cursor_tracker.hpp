#pragma once

#include <bytee/math/vec.hpp>

#include <optional>

namespace bytee::platform::detail {

// Turns cursor positions into motion. Where the cursor was unknown (outside the window) or was put somewhere by the
// system, there is none: motion never jumps. Double precision, because a captured cursor's position grows without
// limits.
class CursorTracker {
private:
    struct Position {
        double x = 0.0;
        double y = 0.0;
    };

    std::optional<Position> last_;

public:
    // The cursor is at a new position: the motion since the last one.
    [[nodiscard]] math::Vec2 move(double x, double y) noexcept {
        const Position from = last_.value_or(Position{.x = x, .y = y});
        last_ = Position{.x = x, .y = y};
        return {.x = static_cast<float>(x - from.x), .y = static_cast<float>(y - from.y)};
    }
    // The cursor was put here, which is no motion.
    void place(double x, double y) noexcept { last_ = Position{.x = x, .y = y}; }
    // The cursor left: wherever it comes back is no motion.
    void lose() noexcept { last_.reset(); }
};

} // namespace bytee::platform::detail
