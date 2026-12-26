// Windows: renderers present to the HWND.

#include "glfw.hpp"
#include "native.hpp"

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

namespace bytee::platform::detail {

NativeHandle attach_native(GLFWwindow* window) {
    return Win32Handle{.instance = GetModuleHandleW(nullptr), .window = glfwGetWin32Window(window)};
}

void update_native_scale(const NativeHandle&, float) {}

} // namespace bytee::platform::detail
