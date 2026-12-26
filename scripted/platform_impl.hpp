#pragma once

// Private to bytee::platform_scripted: a platform and windows made of nothing but their state (docs/architecture.md
// §11).

#include <bytee/platform/detail/platform_core.hpp>

#include <atomic>
#include <cstdint>
#include <string>

namespace bytee::platform::detail {

struct PlatformImpl {
    PlatformCore core;
    WindowImpl* focused = nullptr; // at most one window has the keyboard, like on a real system
    std::atomic<std::uint32_t> wake_count{0};

    explicit PlatformImpl(const PlatformDesc& desc)
        : core(desc) {}

    // Gives the keyboard to `window` (null: to another program), taking it from the one that had it.
    void focus(WindowImpl* window) noexcept;
};

struct WindowImpl {
    PlatformImpl& platform;
    WindowCore core;
    std::string title;
    bool visible;

    WindowImpl(PlatformImpl& owner, WindowId id, const WindowDesc& desc);
    WindowImpl(const WindowImpl&) = delete;
    WindowImpl& operator=(const WindowImpl&) = delete;
    ~WindowImpl();
};

} // namespace bytee::platform::detail
