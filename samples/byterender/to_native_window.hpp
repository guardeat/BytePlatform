#pragma once

// The one place where BytePlatform and ByteRender meet: a window as ByteRender wants it described.

#include <bytee/platform/native_handle.hpp>
#include <bytee/render/rhi/native_window.hpp>

#include <variant>

namespace bytee::samples {

namespace detail {

struct ToNativeWindow {
    using NativeWindow = render::rhi::NativeWindow;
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

[[nodiscard]] inline render::rhi::NativeWindow to_native_window(const platform::NativeHandle& handle) noexcept {
    return std::visit(detail::ToNativeWindow{}, handle);
}

} // namespace bytee::samples
