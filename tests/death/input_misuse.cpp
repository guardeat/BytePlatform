// Programmer errors against the input API.

#include "cases.hpp"

#include <bytee/platform/gamepad.hpp>

void bytee::tests::death::dead_zone_radius() {
    static_cast<void>(platform::apply_dead_zone({0.5f, 0.0f}, 1.0f));
}
