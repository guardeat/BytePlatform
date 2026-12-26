// macOS: a borderless window over the whole screen. GLFW's own fullscreen always picks one of the video modes it lists,
// and it lists no Retina modes, so on most Macs it would change the resolution.

#include "fullscreen.hpp"

#define GLFW_EXPOSE_NATIVE_COCOA
#include <GLFW/glfw3native.h>

#import <AppKit/AppKit.h>

namespace bytee::platform::detail {

void cover_monitor(GLFWwindow* window, GLFWmonitor* monitor, const GLFWvidmode& mode) noexcept {
    int x = 0;
    int y = 0;
    glfwGetMonitorPos(monitor, &x, &y);
    glfwSetWindowAttrib(window, GLFW_DECORATED, GLFW_FALSE);
    glfwSetWindowAttrib(window, GLFW_RESIZABLE, GLFW_FALSE);
    glfwSetWindowSize(window, mode.width, mode.height);
    glfwSetWindowPos(window, x, y);
    update_covering(window, glfwGetWindowAttrib(window, GLFW_FOCUSED) == GLFW_TRUE);
}

void uncover_monitor(GLFWwindow* window, const WindowedState& back) noexcept {
    update_covering(window, false);
    glfwSetWindowAttrib(window, GLFW_DECORATED, GLFW_TRUE);
    glfwSetWindowAttrib(window, GLFW_RESIZABLE, back.resizable ? GLFW_TRUE : GLFW_FALSE);
    glfwSetWindowSize(window, back.place.width, back.place.height);
    glfwSetWindowPos(window, back.place.x, back.place.y);
}

// With the focus it is above the menu bar and the Dock; without, an ordinary window that others can cover.
void update_covering(GLFWwindow* window, bool focused) noexcept {
    if (glfwGetPlatform() == GLFW_PLATFORM_COCOA) { // not headless
        [glfwGetCocoaWindow(window) setLevel:focused ? NSMainMenuWindowLevel + 1 : NSNormalWindowLevel];
    }
}

} // namespace bytee::platform::detail
