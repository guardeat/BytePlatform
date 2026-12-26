// The engine functions of the scripted implementation: nothing happens but what a test scripts (script.cpp).

#include "engine.hpp"

#include "platform_impl.hpp"

namespace bytee::platform::detail {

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

void set_cursor_captured(WindowImpl&, bool) {}

NativeHandle native_handle(const WindowImpl&) noexcept {
    return HeadlessHandle{};
}

} // namespace engine

} // namespace bytee::platform::detail
