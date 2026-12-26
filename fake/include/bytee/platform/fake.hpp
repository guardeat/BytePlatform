#pragma once

// Scripting the fake implementation (bytee::platform_fake only): what the user and the system do, and what the program
// did to its windows. For testing code that uses a Platform; code that only needs an Input needs no platform at all
// (Input::update takes any events).
//
//   platform::Platform platform = *platform::Platform::create();
//   platform::Window window = *platform.create_window();
//   platform::fake::push_event(platform, platform::KeyPressed{.window = window.id(), .key = platform::Key::Escape});
//   platform::fake::click_close(window);
//   platform.poll(); // events() now lists both, and window.should_close()
//
// Everything goes through the platform's own event queue, so its capacity and order are the real ones. Windows open at
// scale 1; a visible one takes the keyboard from the others. Waiting never sleeps.

#include <bytee/platform/event.hpp>
#include <bytee/platform/platform.hpp>
#include <bytee/platform/window.hpp>

#include <cstdint>
#include <string_view>

namespace bytee::platform::fake {

// Something happens: keyboard, text, mouse and gamepad events. What happens to windows has its own functions below,
// which keep the window's state in step (asserted), and only the queue makes EventsLost (asserted).
void push_event(Platform& platform, const Event& event);

void click_close(Window& window);
// The user resizes the window (points); its framebuffer follows with the scale.
void resize(Window& window, Size size);
// The window moves to a screen with another scale (positive, asserted), which also changes its framebuffer.
void set_content_scale(Window& window, float scale);
// The window gets the keyboard (from the one that had it), or loses it to another program.
void set_focused(Window& window, bool focused);
// A minimized window has no framebuffer (as on Windows) and no keyboard; restored, it has both again.
void set_minimized(Window& window, bool minimized);

[[nodiscard]] std::string_view title(const Window& window) noexcept;
[[nodiscard]] bool is_visible(const Window& window) noexcept;
[[nodiscard]] std::uint32_t wake_count(const Platform& platform) noexcept;

} // namespace bytee::platform::fake
