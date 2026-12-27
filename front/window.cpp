// Window's definitions, shared by every implementation.

#include "engine.hpp"
#include "platform_impl.hpp"

#include <bytee/platform/config.hpp>

#include <utility>

namespace bytee::platform {

namespace {

detail::WindowImpl& checked(const std::unique_ptr<detail::WindowImpl>& impl) noexcept {
    BYTEE_PLATFORM_ASSERT(impl != nullptr, "the window was moved from");
    impl->core.platform().assert_thread();
    return *impl;
}

void assert_destroyable(const std::unique_ptr<detail::WindowImpl>& impl) noexcept {
    if (impl != nullptr) {
        impl->core.platform().assert_thread();
    }
}

} // namespace

Window::Window(std::unique_ptr<detail::WindowImpl> impl) noexcept
    : impl_(std::move(impl)) {}
Window::Window(Window&& other) noexcept = default;
Window& Window::operator=(Window&& other) noexcept {
    if (this != &other) {
        assert_destroyable(impl_);
        impl_ = std::move(other.impl_);
    }
    return *this;
}
Window::~Window() {
    assert_destroyable(impl_);
}

WindowId Window::id() const noexcept {
    return checked(impl_).core.id();
}

Size Window::size() const noexcept {
    return checked(impl_).core.state().size;
}

Size Window::framebuffer_size() const noexcept {
    return checked(impl_).core.state().framebuffer;
}

float Window::content_scale() const noexcept {
    return checked(impl_).core.state().scale;
}

bool Window::is_focused() const noexcept {
    return checked(impl_).core.state().focused;
}

bool Window::is_minimized() const noexcept {
    return checked(impl_).core.state().minimized;
}

bool Window::should_close() const noexcept {
    return checked(impl_).core.should_close();
}

void Window::request_close() noexcept {
    checked(impl_).core.report_close_request();
}

void Window::cancel_close() noexcept {
    checked(impl_).core.cancel_close();
}

void Window::set_title(std::string_view title) {
    detail::engine::set_title(checked(impl_), title);
}

void Window::set_visible(bool visible) {
    if (!visible) {
        leave_fullscreen();
    }
    detail::engine::set_visible(checked(impl_), visible);
}

Result<void> Window::enter_fullscreen(std::optional<MonitorId> monitor) {
    detail::WindowImpl& impl = checked(impl_);
    if (impl.core.fullscreen && !monitor) { // it covers the one it is on
        return {};
    }
    return detail::engine::enter_fullscreen(impl, monitor).transform([&impl] { impl.core.fullscreen = true; });
}

void Window::leave_fullscreen() {
    detail::WindowImpl& impl = checked(impl_);
    if (impl.core.fullscreen) {
        impl.core.fullscreen = false;
        detail::engine::leave_fullscreen(impl);
    }
}

bool Window::is_fullscreen() const noexcept {
    return checked(impl_).core.fullscreen;
}

void Window::set_cursor_captured(bool captured) {
    detail::WindowImpl& impl = checked(impl_);
    if (captured != impl.core.cursor_captured) {
        impl.core.cursor_captured = captured;
        detail::engine::set_cursor_captured(impl, captured);
    }
}

bool Window::is_cursor_captured() const noexcept {
    return checked(impl_).core.cursor_captured;
}

void Window::set_cursor_shape(CursorShape shape) {
    detail::WindowImpl& impl = checked(impl_);
    if (shape != impl.core.cursor_shape) {
        impl.core.cursor_shape = shape;
        detail::engine::set_cursor_shape(impl, shape);
    }
}

CursorShape Window::cursor_shape() const noexcept {
    return checked(impl_).core.cursor_shape;
}

NativeHandle Window::native_handle() const noexcept {
    return detail::engine::native_handle(checked(impl_));
}

} // namespace bytee::platform
