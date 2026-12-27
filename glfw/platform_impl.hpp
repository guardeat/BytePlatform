#pragma once

// Private to bytee::platform_glfw: what a Platform and a Window are made of (docs/architecture.md §10).

#include "cursor_tracker.hpp"
#include "cursors.hpp"
#include "fullscreen.hpp"
#include "gamepads.hpp"
#include "glfw.hpp"
#include "session.hpp"

#include <bytee/platform/detail/platform_core.hpp>
#include <bytee/platform/native_handle.hpp>
#include <bytee/platform/size.hpp>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <utility>

namespace bytee::platform::detail {

struct PlatformImpl {
    GlfwSession session; // first: windows and events need it
    PlatformCore core;
    GamepadSlots gamepads;
    Cursors cursors;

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
    Cursors& cursors; // the platform's
    WindowCore core;
    CursorTracker cursor;
    WindowedState windowed; // set when it becomes fullscreen

    WindowImpl(PlatformImpl& platform, WindowId id, GlfwWindow window);
    WindowImpl(const WindowImpl&) = delete;
    WindowImpl& operator=(const WindowImpl&) = delete;
};

// For GLFW's callbacks.
[[nodiscard]] inline WindowImpl& impl_of(GLFWwindow* window) noexcept {
    return *static_cast<WindowImpl*>(glfwGetWindowUserPointer(window));
}

[[nodiscard]] inline Size to_size(int width, int height) noexcept {
    return {.width = static_cast<std::uint32_t>(std::max(width, 0)),
            .height = static_cast<std::uint32_t>(std::max(height, 0))};
}

// Reports the size and the framebuffer that GLFW knows now (engine_window.cpp).
void report_current_size(WindowImpl& impl) noexcept;

// Keyboard, text and mouse callbacks (input_callbacks.cpp).
void set_input_callbacks(GLFWwindow* window) noexcept;

} // namespace bytee::platform::detail
