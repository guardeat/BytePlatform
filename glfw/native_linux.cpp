// Linux: renderers present to an X11 window or a Wayland surface, whichever GLFW runs on.

#include "glfw.hpp"
#include "native.hpp" // before the X11 headers below: their macros (None, Bool, ...) must not reach it

#define GLFW_EXPOSE_NATIVE_X11
#define GLFW_EXPOSE_NATIVE_WAYLAND
#include <GLFW/glfw3native.h>

namespace bytee::platform::detail {

NativeHandle attach_native(GLFWwindow* window) {
    if (glfwGetPlatform() == GLFW_PLATFORM_WAYLAND) {
        return WaylandHandle{.display = glfwGetWaylandDisplay(), .surface = glfwGetWaylandWindow(window)};
    }
    return XlibHandle{.display = glfwGetX11Display(), .window = glfwGetX11Window(window)};
}

void update_native_scale(const NativeHandle&, float) {}

} // namespace bytee::platform::detail
