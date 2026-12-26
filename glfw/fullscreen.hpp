#pragma once

// How a window covers a monitor, without changing its resolution: fullscreen_macos.mm on macOS, fullscreen.cpp
// elsewhere.

#include "glfw.hpp"

namespace bytee::platform::detail {

// Where a window or a monitor is on the desktop, in GLFW's units.
struct Placement {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

// What a window goes back to after fullscreen.
struct WindowedState {
    Placement place;
    bool resizable = true;
};

// `mode`: the monitor's current one.
void cover_monitor(GLFWwindow* window, GLFWmonitor* monitor, const GLFWvidmode& mode) noexcept;
void uncover_monitor(GLFWwindow* window, const WindowedState& back) noexcept;
// A window that covers a monitor got or lost the focus.
void update_covering(GLFWwindow* window, bool focused) noexcept;

} // namespace bytee::platform::detail
