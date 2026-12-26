#pragma once

// The part of a window that differs between operating systems (native_<system>).

#include <bytee/platform/native_handle.hpp>

struct GLFWwindow;

namespace bytee::platform::detail {

// Makes a window that is not headless ready to be presented to, and describes it.
[[nodiscard]] NativeHandle attach_native(GLFWwindow* window);

// The window's content scale changed.
void update_native_scale(const NativeHandle& handle, float scale);

} // namespace bytee::platform::detail
