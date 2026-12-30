#pragma once

// The one place where BytePlatform and ByteGPU meet: a window as ByteGPU wants it described.

#include <bytee/gpu/native_window.hpp>
#include <bytee/platform/native_handle.hpp>

#include <variant>

namespace bytee::samples {

namespace detail {

struct ToNativeWindow {
    using NativeWindow = gpu::NativeWindow;
    using Platform = NativeWindow::Platform;

    NativeWindow operator()(const platform::MetalHandle& metal) const noexcept {
        return {.platform = Platform::Metal, .handle = metal.layer};
    }
    NativeWindow operator()(const platform::Win32Handle& win32) const noexcept {
        return {.platform = Platform::Win32, .display = win32.instance, .handle = win32.window};
    }
    NativeWindow operator()(const platform::XlibHandle& xlib) const noexcept {
        return {.platform = Platform::Xlib, .display = xlib.display, .id = xlib.window};
    }
    NativeWindow operator()(const platform::WaylandHandle& wayland) const noexcept {
        return {.platform = Platform::Wayland, .display = wayland.display, .handle = wayland.surface};
    }
    NativeWindow operator()(const platform::HeadlessHandle&) const noexcept { return {}; }
};

} // namespace detail

[[nodiscard]] inline gpu::NativeWindow to_native_window(const platform::NativeHandle& handle) noexcept {
    return std::visit(detail::ToNativeWindow{}, handle);
}

} // namespace bytee::samples
