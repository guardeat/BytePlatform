// The engine functions of the scripted implementation: nothing happens but what a test scripts (script.cpp).

#include "engine.hpp"

#include "platform_impl.hpp"

#include <algorithm>
#include <cmath>
#include <format>

namespace bytee::platform::detail {

namespace {

// The size in pixels of a framebuffer for `size` points.
Size scaled(Size size, float scale) noexcept {
    const auto pixels = [scale](std::uint32_t points) {
        return static_cast<std::uint32_t>(std::lround(static_cast<float>(points) * scale));
    };
    return {.width = pixels(size.width), .height = pixels(size.height)};
}

} // namespace

PlatformImpl::PlatformImpl(const PlatformDesc& desc)
    : core(desc) {
    connect_monitor({.width = 1920, .height = 1080}, 1.0f);
}

MonitorId PlatformImpl::connect_monitor(Size size, float scale) {
    const MonitorId id = core.next_monitor_id();
    monitors.push_back({.id = id,
                        .name = std::format("Scripted monitor {}", id.value()),
                        .size = size,
                        .scale = scale,
                        .refresh_rate = 60});
    return id;
}

const Monitor* PlatformImpl::find_monitor(MonitorId id) const noexcept {
    const auto found = std::ranges::find(monitors, id, &Monitor::id);
    return found == monitors.end() ? nullptr : &*found;
}

void PlatformImpl::focus(WindowImpl* window) noexcept {
    if (focused != nullptr && focused != window) {
        focused->core.report_focused(false);
    }
    focused = window;
    if (window != nullptr) {
        window->core.report_focused(true);
    }
}

WindowImpl::WindowImpl(PlatformImpl& owner, WindowId id, const WindowDesc& desc)
    : platform(owner)
    , core(owner.core, id, {.size = desc.size, .framebuffer = desc.size})
    , title(desc.title)
    , visible(desc.visible) {
    if (visible) {
        platform.focus(this);
    }
}

WindowImpl::~WindowImpl() {
    if (platform.focused == this) {
        platform.focus(nullptr);
    }
}

void WindowImpl::report_size(Size size) noexcept {
    core.report_size(size, core.state().minimized ? Size{} : scaled(size, core.state().scale));
}

namespace engine {

Result<std::unique_ptr<PlatformImpl>> create_platform(const PlatformDesc& desc) {
    return std::make_unique<PlatformImpl>(desc);
}

// Scripted events are already in the queue.
void poll(PlatformImpl&) {}

// Never sleeps: nothing could wake a test up.
void wait(PlatformImpl&, std::optional<float>) {}

void wake(PlatformImpl& impl) noexcept {
    impl.wake_count.fetch_add(1, std::memory_order_relaxed);
}

Result<std::unique_ptr<WindowImpl>> create_window(PlatformImpl& impl, WindowId id, const WindowDesc& desc) {
    return std::make_unique<WindowImpl>(impl, id, desc);
}

void set_title(WindowImpl& impl, std::string_view title) {
    impl.title = title;
}

void set_visible(WindowImpl& impl, bool visible) {
    if (visible == impl.visible) {
        return;
    }
    impl.visible = visible;
    if (visible) {
        impl.platform.focus(&impl);
    } else if (impl.platform.focused == &impl) {
        impl.platform.focus(nullptr);
    }
}

std::vector<Monitor> monitors(PlatformImpl& impl) {
    return impl.monitors;
}

Result<void> enter_fullscreen(WindowImpl& impl, std::optional<MonitorId> id) {
    const std::vector<Monitor>& connected = impl.platform.monitors;
    const Monitor* primary = connected.empty() ? nullptr : &connected.front();
    const Monitor* monitor = id ? impl.platform.find_monitor(*id) : primary;
    if (monitor == nullptr) {
        return make_error(ErrorCode::Unavailable, "fullscreen: the monitor is not connected");
    }
    if (!impl.core.fullscreen) {
        impl.windowed = {.size = impl.core.state().size, .scale = impl.core.state().scale};
    }
    set_visible(impl, true);
    impl.core.report_scale(monitor->scale);
    impl.report_size(monitor->size);
    return {};
}

void leave_fullscreen(WindowImpl& impl) {
    impl.core.report_scale(impl.windowed.scale);
    impl.report_size(impl.windowed.size);
}

void set_cursor_captured(WindowImpl&, bool) {}

void set_cursor_shape(WindowImpl&, CursorShape) {}

std::optional<std::string> clipboard_text(PlatformImpl& impl) {
    return impl.clipboard;
}

void set_clipboard_text(PlatformImpl& impl, std::string_view text) {
    impl.clipboard = text;
}

NativeHandle native_handle(const WindowImpl&) noexcept {
    return HeadlessHandle{};
}

} // namespace engine

} // namespace bytee::platform::detail
