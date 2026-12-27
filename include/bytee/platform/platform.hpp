#pragma once

// Platform: the connection to the operating system. It opens windows and collects events. Declared here once and
// defined by the implementation library a program links (docs/architecture.md §4).
//
//   Result<Platform> platform = Platform::create();
//   if (!platform) { ... }
//   Result<Window> window = platform->create_window({.title = "Game"});
//   if (!window) { ... }
//   Input input;
//   while (!window->should_close()) {
//       platform->poll();
//       input.update(platform->events());
//       ...
//   }

#include <bytee/platform/error.hpp>
#include <bytee/platform/event.hpp>
#include <bytee/platform/monitor.hpp>
#include <bytee/platform/window.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace bytee::platform {

namespace detail {
struct PlatformImpl; // defined by the implementation library
} // namespace detail

struct PlatformDesc {
    static constexpr std::uint32_t k_max_event_capacity = 1u << 20u;

    // Events kept from one poll to the next, in [1, k_max_event_capacity]. Later ones are lost (EventsLost).
    std::uint32_t event_capacity = 1024;
    // Works without a display: windows exist, but nobody sees them (servers, tests).
    bool headless = false;
};

// Move-only; must outlive its windows (asserted). Used only on the thread that created it (asserted), which must be
// the program's main thread on macOS; only wake may be called from other threads.
class Platform {
private:
    std::unique_ptr<detail::PlatformImpl> impl_;

public:
    // InvalidArgument: an event capacity out of range. AlreadyExists: the implementation allows one platform at a time
    // and one is alive. Unavailable: there is no display. SystemFailure: the system refused.
    [[nodiscard]] static Result<Platform> create(const PlatformDesc& desc = {});

    Platform(Platform&& other) noexcept; // windows stay valid
    Platform& operator=(Platform&& other) noexcept;
    Platform(const Platform&) = delete;
    Platform& operator=(const Platform&) = delete;
    ~Platform();

    // InvalidArgument: a size out of range. SystemFailure: the system refused.
    [[nodiscard]] Result<Window> create_window(const WindowDesc& desc = {});

    // The connected monitors, the primary one first; empty without any. Allocates: for settings menus, not every frame.
    [[nodiscard]] std::vector<Monitor> monitors() const;

    // The system's clipboard, shared with other programs. None: it holds no text. UTF-8.
    [[nodiscard]] std::optional<std::string> clipboard_text() const;
    void set_clipboard_text(std::string_view text);

    // Collects what happened since the last poll or wait: events() lists it, and windows report it.
    void poll();
    // The same, but first sleeps until something happens, if nothing has yet: for minimized games and tools. May return
    // without any event. Gamepads do not end a wait with every implementation (GLFW: they do not).
    void wait();
    void wait_for(float seconds); // sleeps at most this long (finite and not negative, asserted)
    // Ends a wait, or the next one if none is going on. May be called from any thread.
    void wake() noexcept;

    // What the last poll or wait collected, in the order it happened. Valid until the next one; opening and closing
    // windows meanwhile does not change it.
    [[nodiscard]] std::span<const Event> events() const noexcept;

private:
    friend struct detail::ImplAccess;

    explicit Platform(std::unique_ptr<detail::PlatformImpl> impl) noexcept;
};

} // namespace bytee::platform
