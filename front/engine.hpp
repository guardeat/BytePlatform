#pragma once

// The engine interface: what an implementation defines (in namespace bytee::platform::detail::engine) for the front-end
// (front/*.cpp, compiled into every implementation) to call. The front-end has already validated descriptions and
// checked threads and preconditions; an engine function only talks to the system.
//
// Every front-end source includes "platform_impl.hpp", the implementation's own (found on its include path), which
// defines PlatformImpl with a PlatformCore member named `core` and WindowImpl with a WindowCore member named `core`.
// What happens to windows goes through WindowCore's report functions; other events are pushed to PlatformCore::events.
// Destroying a WindowImpl closes the window.

#include <bytee/platform/error.hpp>
#include <bytee/platform/ids.hpp>
#include <bytee/platform/monitor.hpp>
#include <bytee/platform/native_handle.hpp>
#include <bytee/platform/platform.hpp>
#include <bytee/platform/window.hpp>

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace bytee::platform::detail::engine {

[[nodiscard]] Result<std::unique_ptr<PlatformImpl>> create_platform(const PlatformDesc& desc);
void poll(PlatformImpl& impl);
void wait(PlatformImpl& impl, std::optional<float> seconds);                 // none: until something happens
void wake(PlatformImpl& impl) noexcept;                                      // from any thread
[[nodiscard]] std::optional<std::string> clipboard_text(PlatformImpl& impl); // none: no text
void set_clipboard_text(PlatformImpl& impl, std::string_view text);
[[nodiscard]] std::vector<Monitor> monitors(PlatformImpl& impl); // the primary one first

[[nodiscard]] Result<std::unique_ptr<WindowImpl>> create_window(PlatformImpl& impl, WindowId id,
                                                                const WindowDesc& desc);
void set_title(WindowImpl& impl, std::string_view title);
void set_visible(WindowImpl& impl, bool visible); // never hides a fullscreen window
// Shows the window, and reports its size as far as it is known. core.fullscreen tells whether it is fullscreen already
// (then a monitor is given); the front-end sets it.
[[nodiscard]] Result<void> enter_fullscreen(WindowImpl& impl, std::optional<MonitorId> monitor);
void leave_fullscreen(WindowImpl& impl);                    // only called for fullscreen windows
void set_cursor_captured(WindowImpl& impl, bool captured);  // only called when it changes
void set_cursor_shape(WindowImpl& impl, CursorShape shape); // only called when it changes
[[nodiscard]] NativeHandle native_handle(const WindowImpl& impl) noexcept;

} // namespace bytee::platform::detail::engine
