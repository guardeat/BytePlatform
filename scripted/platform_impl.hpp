#pragma once

// Private to bytee::platform_scripted: a platform and windows made of nothing but their state (docs/architecture.md
// §11).

#include <bytee/platform/detail/platform_core.hpp>
#include <bytee/platform/monitor.hpp>

#include <atomic>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace bytee::platform::detail {

struct PlatformImpl {
    PlatformCore core;
    WindowImpl* focused = nullptr; // at most one window has the keyboard, like on a real system
    std::atomic<std::uint32_t> wake_count{0};
    std::vector<Monitor> monitors;
    std::optional<std::string> clipboard; // its own, not the system's

    explicit PlatformImpl(const PlatformDesc& desc);

    MonitorId connect_monitor(Size size, float scale);
    [[nodiscard]] const Monitor* find_monitor(MonitorId id) const noexcept; // null: not connected

    // Gives the keyboard to `window` (null: to another program), taking it from the one that had it.
    void focus(WindowImpl* window) noexcept;
};

// What a window goes back to after fullscreen.
struct WindowedState {
    Size size;
    float scale = 1.0f;
};

struct WindowImpl {
    PlatformImpl& platform;
    WindowCore core;
    std::string title;
    bool visible;
    WindowedState windowed; // set when it becomes fullscreen

    WindowImpl(PlatformImpl& owner, WindowId id, const WindowDesc& desc);
    WindowImpl(const WindowImpl&) = delete;
    WindowImpl& operator=(const WindowImpl&) = delete;
    ~WindowImpl();

    // Reports `size` with the framebuffer that belongs to the scale and to whether the window is minimized.
    void report_size(Size size) noexcept;
};

} // namespace bytee::platform::detail
