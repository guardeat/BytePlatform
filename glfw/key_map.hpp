#pragma once

// GLFW's keys and mouse buttons in terms of ours.

#include <bytee/platform/key.hpp>

#include <optional>

namespace bytee::platform::detail {

// None for keys without a name here (GLFW_KEY_UNKNOWN, F25).
[[nodiscard]] std::optional<Key> to_key(int glfw_key) noexcept;
// None for buttons beyond the side buttons.
[[nodiscard]] std::optional<MouseButton> to_mouse_button(int glfw_button) noexcept;

} // namespace bytee::platform::detail
