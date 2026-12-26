// Programmer errors against the input API and the frame clock.

#include "cases.hpp"

#include <bytee/platform/frame_clock.hpp>
#include <bytee/platform/gamepad.hpp>

void bytee::tests::death::dead_zone_radius() {
    static_cast<void>(platform::apply_dead_zone({0.5f, 0.0f}, 1.0f));
}

void bytee::tests::death::frame_clock_limit() {
    static_cast<void>(platform::FrameClock{0.0f});
}
