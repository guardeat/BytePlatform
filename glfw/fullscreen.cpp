// Windows, X11 and Wayland: GLFW's own fullscreen. Given the monitor's current mode, it changes no resolution.

#include "fullscreen.hpp"

namespace bytee::platform::detail {

void cover_monitor(GLFWwindow* window, GLFWmonitor* monitor, const GLFWvidmode& mode) noexcept {
    glfwSetWindowMonitor(window, monitor, 0, 0, mode.width, mode.height, mode.refreshRate);
}

void uncover_monitor(GLFWwindow* window, const WindowedState& back) noexcept {
    const Placement& place = back.place;
    glfwSetWindowMonitor(window, nullptr, place.x, place.y, place.width, place.height, GLFW_DONT_CARE);
}

void update_covering(GLFWwindow*, bool) noexcept {} // GLFW minimizes it when it loses the focus

} // namespace bytee::platform::detail
