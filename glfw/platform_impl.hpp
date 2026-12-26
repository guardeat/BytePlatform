#pragma once

// Private to bytee::platform_glfw: what a Platform and a Window are made of (docs/architecture.md §10).

#include "cursor_tracker.hpp"
#include "gamepads.hpp"
#include "glfw.hpp"
#include "session.hpp"

#include <bytee/platform/detail/platform_core.hpp>
#include <bytee/platform/native_handle.hpp>

#include <memory>
#include <utility>

namespace bytee::platform::detail {

struct PlatformImpl {
    GlfwSession session; // first: windows and events need it
    PlatformCore core;
    GamepadSlots gamepads;

    PlatformImpl(GlfwSession glfw, const PlatformDesc& desc)
        : session(std::move(glfw))
        , core(desc) {}
};

struct GlfwWindowDeleter {
    void operator()(GLFWwindow* window) const noexcept { glfwDestroyWindow(window); }
};
using GlfwWindow = std::unique_ptr<GLFWwindow, GlfwWindowDeleter>;

// GLFW's callbacks find it through the window's user pointer, so it stays where it is.
struct WindowImpl {
    GlfwWindow handle;
    NativeHandle native;
    WindowCore core;
    CursorTracker cursor;

    WindowImpl(PlatformImpl& platform, WindowId id, GlfwWindow window);
    WindowImpl(const WindowImpl&) = delete;
    WindowImpl& operator=(const WindowImpl&) = delete;
};

// For GLFW's callbacks.
[[nodiscard]] inline WindowImpl& impl_of(GLFWwindow* window) noexcept {
    return *static_cast<WindowImpl*>(glfwGetWindowUserPointer(window));
}

// Keyboard, text and mouse callbacks (input_callbacks.cpp).
void set_input_callbacks(GLFWwindow* window) noexcept;

} // namespace bytee::platform::detail
