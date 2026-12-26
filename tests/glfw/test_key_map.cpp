// key_map.hpp: GLFW's keys and buttons.

#include "glfw.hpp"
#include "key_map.hpp"

#include <doctest/doctest.h>

#include <cstddef>
#include <set>

namespace platform = bytee::platform;
using platform::detail::to_key;
using platform::detail::to_mouse_button;

TEST_CASE("Every key is reached from GLFW, and only IntlBackslash from two of its keys") {
    std::set<platform::Key> reached;
    std::size_t mapped = 0;
    for (int key = GLFW_KEY_UNKNOWN; key <= GLFW_KEY_LAST; ++key) {
        if (const auto named = to_key(key)) {
            reached.insert(*named);
            ++mapped;
        }
    }
    CHECK(reached.size() == platform::k_key_count);
    CHECK(mapped == platform::k_key_count + 1);
}

TEST_CASE("Keys keep their meaning; those without a name have none") {
    CHECK(to_key(GLFW_KEY_W) == platform::Key::W);
    CHECK(to_key(GLFW_KEY_0) == platform::Key::Digit0);
    CHECK(to_key(GLFW_KEY_KP_ENTER) == platform::Key::KeypadEnter);
    CHECK(to_key(GLFW_KEY_RIGHT_SUPER) == platform::Key::RightSuper);
    CHECK_FALSE(to_key(GLFW_KEY_UNKNOWN).has_value());
    CHECK_FALSE(to_key(GLFW_KEY_F25).has_value());
    CHECK(to_mouse_button(GLFW_MOUSE_BUTTON_MIDDLE) == platform::MouseButton::Middle);
    CHECK_FALSE(to_mouse_button(GLFW_MOUSE_BUTTON_8).has_value());
}
