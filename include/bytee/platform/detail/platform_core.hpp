#pragma once

// What every implementation's platform and windows have in common. An implementation's PlatformImpl and WindowImpl
// each hold one as a member named `core`.

#include <bytee/platform/config.hpp>
#include <bytee/platform/cursor_shape.hpp>
#include <bytee/platform/detail/event_queue.hpp>
#include <bytee/platform/ids.hpp>
#include <bytee/platform/platform.hpp>
#include <bytee/platform/size.hpp>

#include <cstdint>
#include <thread>

namespace bytee::platform::detail {

struct PlatformCore {
    EventQueue events;
    std::thread::id thread = std::this_thread::get_id(); // the one everything but wake is called on
    std::uint32_t last_window_id = 0;
    std::uint32_t last_gamepad_id = 0;
    std::uint32_t last_monitor_id = 0;
    std::uint32_t window_count = 0; // alive

    explicit PlatformCore(const PlatformDesc& desc)
        : events(desc.event_capacity) {}

    [[nodiscard]] WindowId next_window_id() noexcept { return WindowId{++last_window_id}; }
    [[nodiscard]] GamepadId next_gamepad_id() noexcept { return GamepadId{++last_gamepad_id}; }
    [[nodiscard]] MonitorId next_monitor_id() noexcept { return MonitorId{++last_monitor_id}; }

    void assert_thread() const noexcept {
        BYTEE_PLATFORM_ASSERT(std::this_thread::get_id() == thread,
                              "called on another thread than the one that created the platform");
    }
};

// What a window reports about itself.
struct WindowState {
    Size size;        // points
    Size framebuffer; // pixels
    float scale = 1.0f;
    bool focused = false;
    bool minimized = false;
};

// A window's id and state. The state changes only through the report functions, which also make the event, so the two
// always agree; reporting what is already so does nothing.
class WindowCore {
private:
    PlatformCore* platform_;
    WindowId id_;
    WindowState state_;
    bool should_close_ = false;

public:
    bool cursor_captured = false;
    CursorShape cursor_shape = CursorShape::Arrow;
    bool fullscreen = false;

    // `state`: as the window was opened, without events. Not focused yet: getting the focus is reported.
    WindowCore(PlatformCore& platform, WindowId id, const WindowState& state) noexcept
        : platform_(&platform)
        , id_(id)
        , state_(state) {
        ++platform_->window_count;
    }
    WindowCore(const WindowCore&) = delete;
    WindowCore& operator=(const WindowCore&) = delete;
    // A window closed while it has the keyboard gives it up, or keys held at that moment would stay down.
    ~WindowCore() {
        report_focused(false);
        --platform_->window_count;
    }

    [[nodiscard]] PlatformCore& platform() const noexcept { return *platform_; }
    [[nodiscard]] WindowId id() const noexcept { return id_; }
    [[nodiscard]] const WindowState& state() const noexcept { return state_; }
    [[nodiscard]] bool should_close() const noexcept { return should_close_; }

    void report_size(Size size, Size framebuffer) noexcept {
        if (size != state_.size || framebuffer != state_.framebuffer) {
            state_.size = size;
            state_.framebuffer = framebuffer;
            platform_->events.push(WindowResized{.window = id_, .size = size, .framebuffer = framebuffer});
        }
    }
    void report_scale(float scale) noexcept {
        if (scale != state_.scale) {
            state_.scale = scale;
            platform_->events.push(WindowScaleChanged{.window = id_, .scale = scale});
        }
    }
    void report_focused(bool focused) noexcept {
        if (focused != state_.focused) {
            state_.focused = focused;
            platform_->events.push(focused ? Event{WindowFocused{id_}} : Event{WindowUnfocused{id_}});
        }
    }
    void report_minimized(bool minimized) noexcept {
        if (minimized != state_.minimized) {
            state_.minimized = minimized;
            platform_->events.push(minimized ? Event{WindowMinimized{id_}} : Event{WindowRestored{id_}});
        }
    }
    // Every request is an event, also when an earlier one still stands.
    void report_close_request() noexcept {
        should_close_ = true;
        platform_->events.push(WindowCloseRequested{id_});
    }
    void cancel_close() noexcept { should_close_ = false; }
};

} // namespace bytee::platform::detail
