#pragma once

// What a renderer needs to present to a window, without any window-system type or header. The application converts it
// into its renderer's own description with std::visit; neither library knows the other.

#include <cstdint>
#include <variant>

namespace bytee::platform {

struct MetalHandle {       // macOS
    void* layer = nullptr; // CAMetalLayer*, owned by the window
};

struct Win32Handle {
    void* instance = nullptr; // HINSTANCE
    void* window = nullptr;   // HWND
};

struct XlibHandle {           // Linux, X11
    void* display = nullptr;  // Display*
    std::uint64_t window = 0; // Window
};

struct WaylandHandle {       // Linux, Wayland
    void* display = nullptr; // wl_display*
    void* surface = nullptr; // wl_surface*
};

struct HeadlessHandle {}; // nothing to present to

using NativeHandle = std::variant<HeadlessHandle, MetalHandle, Win32Handle, XlibHandle, WaylandHandle>;

} // namespace bytee::platform
