#pragma once

// Window: one window of the operating system. Created by Platform::create_window; declared here once and defined by the
// implementation library a program links (docs/architecture.md §4).

#include <bytee/platform/cursor_shape.hpp>
#include <bytee/platform/error.hpp>
#include <bytee/platform/ids.hpp>
#include <bytee/platform/native_handle.hpp>
#include <bytee/platform/size.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>

namespace bytee::platform {

namespace detail {
struct WindowImpl; // defined by the implementation library
struct ImplAccess; // how implementations reach it (detail/impl_access.hpp)
} // namespace detail

struct WindowDesc {
    static constexpr std::uint32_t k_max_size = 65535;

    std::string_view title;                  // UTF-8
    Size size{.width = 1280, .height = 720}; // points, each in [1, k_max_size]
    bool resizable = true;                   // by the user
    bool visible = true;                     // false: shown later with set_visible (say, once a first frame is drawn)
};

// Move-only; destroying it closes the window. It must not outlive its platform (asserted), and is used only on the
// thread that created the platform (asserted).
//
// What the window reports (its size, focus, ...) changes together with the matching event: during Platform::poll and
// wait, and in calls that change the window.
class Window {
private:
    std::unique_ptr<detail::WindowImpl> impl_;

public:
    Window(Window&& other) noexcept;
    Window& operator=(Window&& other) noexcept; // closes the window it held
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    ~Window();

    [[nodiscard]] WindowId id() const noexcept; // what events call this window
    [[nodiscard]] Size size() const noexcept;   // points
    // Pixels: what a swapchain needs. Zero while minimized on some systems.
    [[nodiscard]] Size framebuffer_size() const noexcept;
    // The system's scale for text and controls: 1 on ordinary screens, 2 on most Retina ones.
    [[nodiscard]] float content_scale() const noexcept;
    [[nodiscard]] bool is_focused() const noexcept; // has the keyboard
    [[nodiscard]] bool is_minimized() const noexcept;

    // Whether the user (the close button) or request_close asked for the window to close. Nothing closes it but its
    // owner destroying it; cancel_close forgets the request.
    [[nodiscard]] bool should_close() const noexcept;
    void request_close() noexcept; // like the close button: also a WindowCloseRequested event
    void cancel_close() noexcept;

    void set_title(std::string_view title); // UTF-8
    void set_visible(bool visible);         // hiding a fullscreen window ends its fullscreen

    // Covers a monitor (none given: the one the window is on) without borders and without changing its resolution, and
    // shows a hidden window. The new size() may arrive only with a later poll. Some systems minimize the window when
    // the focus goes elsewhere. If the monitor is disconnected, the system moves the window, and leaving still brings
    // its old size back.
    // Unavailable: that monitor is not connected.
    [[nodiscard]] Result<void> enter_fullscreen(std::optional<MonitorId> monitor = std::nullopt);
    void leave_fullscreen(); // back to the size and place it had
    [[nodiscard]] bool is_fullscreen() const noexcept;

    // A captured cursor is hidden and not limited by the window or the screen: mouse look with Mouse::motion.
    void set_cursor_captured(bool captured);
    [[nodiscard]] bool is_cursor_captured() const noexcept;

    // What the cursor looks like over this window (the arrow at first); the arrow where the system has no such cursor.
    void set_cursor_shape(CursorShape shape);
    [[nodiscard]] CursorShape cursor_shape() const noexcept;

    // Valid while the window exists.
    [[nodiscard]] NativeHandle native_handle() const noexcept;

private:
    friend class Platform;
    friend struct detail::ImplAccess;

    explicit Window(std::unique_ptr<detail::WindowImpl> impl) noexcept;
};

} // namespace bytee::platform
