// scripted.hpp: what a test makes happen, and what it can ask.

#include "platform_impl.hpp"

#include <bytee/platform/config.hpp>
#include <bytee/platform/detail/impl_access.hpp>
#include <bytee/platform/scripted.hpp>

#include <cmath>
#include <variant>
#include <vector>

namespace bytee::platform::scripted {

namespace {

using detail::ImplAccess;

template <class... Kinds_>
bool is_any_of(const Event& event) noexcept {
    return (std::holds_alternative<Kinds_>(event) || ...);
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
    ImplAccess::get(window).report_size(size);
}

void set_content_scale(Window& window, float scale) {
    BYTEE_PLATFORM_ASSERT(std::isfinite(scale) && scale > 0.0f, "set_content_scale: {} is not positive", scale);
    detail::WindowImpl& impl = ImplAccess::get(window);
    impl.core.report_scale(scale);
    impl.report_size(impl.core.state().size);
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
    detail::WindowImpl& impl = ImplAccess::get(window);
    if (minimized == impl.core.state().minimized) {
        return;
    }
    impl.core.report_minimized(minimized);
    impl.report_size(impl.core.state().size);
    set_focused(window, !minimized);
}

MonitorId connect_monitor(Platform& platform, Size size, float scale) {
    BYTEE_PLATFORM_ASSERT(std::isfinite(scale) && scale > 0.0f, "connect_monitor: scale {} is not positive", scale);
    return ImplAccess::get(platform).connect_monitor(size, scale);
}

void disconnect_monitor(Platform& platform, MonitorId monitor) {
    std::erase_if(ImplAccess::get(platform).monitors,
                  [monitor](const Monitor& connected) { return connected.id == monitor; });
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
