// scripted.hpp: what a test makes happen, and what it can ask.

#include "platform_impl.hpp"

#include <bytee/platform/config.hpp>
#include <bytee/platform/detail/impl_access.hpp>
#include <bytee/platform/scripted.hpp>

#include <cmath>
#include <variant>

namespace bytee::platform::scripted {

namespace {

using detail::ImplAccess;

template <class... Kinds_>
bool is_any_of(const Event& event) noexcept {
    return (std::holds_alternative<Kinds_>(event) || ...);
}

// The size in pixels of a framebuffer for `size` points.
Size scaled(Size size, float scale) noexcept {
    const auto pixels = [scale](std::uint32_t points) {
        return static_cast<std::uint32_t>(std::lround(static_cast<float>(points) * scale));
    };
    return {.width = pixels(size.width), .height = pixels(size.height)};
}

// Reports `size` with the framebuffer that belongs to the window's scale and to whether it is minimized.
void report_size(detail::WindowCore& core, Size size) noexcept {
    core.report_size(size, core.state().minimized ? Size{} : scaled(size, core.state().scale));
}

} // namespace

void push_event(Platform& platform, const Event& event) {
    BYTEE_PLATFORM_ASSERT((!is_any_of<WindowCloseRequested, WindowResized, WindowScaleChanged, WindowFocused,
                                      WindowUnfocused, WindowMinimized, WindowRestored>(event)),
                          "push_event: window changes have their own functions (resize, set_focused, ...)");
    BYTEE_PLATFORM_ASSERT(!is_any_of<EventsLost>(event), "push_event: only the queue makes EventsLost");
    ImplAccess::get(platform).core.events.push(event);
}

void click_close(Window& window) {
    ImplAccess::get(window).core.report_close_request();
}

void resize(Window& window, Size size) {
    report_size(ImplAccess::get(window).core, size);
}

void set_content_scale(Window& window, float scale) {
    BYTEE_PLATFORM_ASSERT(std::isfinite(scale) && scale > 0.0f, "set_content_scale: {} is not positive", scale);
    detail::WindowCore& core = ImplAccess::get(window).core;
    core.report_scale(scale);
    report_size(core, core.state().size);
}

void set_focused(Window& window, bool focused) {
    detail::WindowImpl& impl = ImplAccess::get(window);
    if (focused) {
        impl.platform.focus(&impl);
    } else if (impl.platform.focused == &impl) {
        impl.platform.focus(nullptr);
    }
}

void set_minimized(Window& window, bool minimized) {
    detail::WindowCore& core = ImplAccess::get(window).core;
    if (minimized == core.state().minimized) {
        return;
    }
    core.report_minimized(minimized);
    report_size(core, core.state().size);
    set_focused(window, !minimized);
}

std::string_view title(const Window& window) noexcept {
    return ImplAccess::get(window).title;
}

bool is_visible(const Window& window) noexcept {
    return ImplAccess::get(window).visible;
}

std::uint32_t wake_count(const Platform& platform) noexcept {
    return ImplAccess::get(platform).wake_count.load(std::memory_order_relaxed);
}

} // namespace bytee::platform::scripted
