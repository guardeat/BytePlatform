// key.hpp: names.

#include <bytee/platform/key.hpp>

#include <doctest/doctest.h>

#include <cstddef>
#include <set>
#include <string_view>

namespace platform = bytee::platform;

TEST_CASE("Every key and mouse button has its own name") {
    std::set<std::string_view> names;
    for (std::size_t i = 0; i < platform::k_key_count; ++i) {
        names.insert(platform::to_string(static_cast<platform::Key>(i)));
    }
    CHECK(names.size() == platform::k_key_count);
    CHECK_FALSE(names.contains("unknown key"));
    CHECK(platform::to_string(platform::Key::LeftShift) == "LeftShift");
    CHECK(platform::to_string(platform::MouseButton::Forward) == "Forward");
    CHECK(platform::to_string(platform::GamepadButton::DpadLeft) == "DpadLeft");
    CHECK(platform::to_string(platform::GamepadStick::Right) == "Right");
    CHECK(platform::to_string(platform::GamepadTrigger::Left) == "Left");
}
