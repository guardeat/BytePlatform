// Platform's definitions, shared by every implementation.

#include "engine.hpp"
#include "platform_impl.hpp"

#include <bytee/platform/config.hpp>
#include <bytee/platform/detail/validation.hpp>

#include <cmath>
#include <optional>
#include <utility>

namespace bytee::platform {

namespace {

// The implementation, for calls that belong to the platform's thread.
detail::PlatformImpl& checked(const std::unique_ptr<detail::PlatformImpl>& impl) noexcept {
    BYTEE_PLATFORM_ASSERT(impl != nullptr, "the platform was moved from");
    impl->core.assert_thread();
    return *impl;
}

void assert_destroyable(const std::unique_ptr<detail::PlatformImpl>& impl) noexcept {
    if (impl != nullptr) {
        impl->core.assert_thread();
        BYTEE_PLATFORM_ASSERT(impl->core.window_count == 0, "the platform is destroyed before {} of its windows",
                              impl->core.window_count);
    }
}

void wait(detail::PlatformImpl& impl, std::optional<float> seconds) {
    if (impl.core.events.has_pending()) { // something has already happened
        detail::engine::poll(impl);
    } else {
        detail::engine::wait(impl, seconds);
    }
    impl.core.events.publish();
}

} // namespace

Result<Platform> Platform::create(const PlatformDesc& desc) {
    if (Result<void> valid = detail::validate(desc); !valid) {
        return std::unexpected{std::move(valid.error())};
    }
    return detail::engine::create_platform(desc).transform(
        [](std::unique_ptr<detail::PlatformImpl> impl) { return Platform{std::move(impl)}; });
}

Platform::Platform(std::unique_ptr<detail::PlatformImpl> impl) noexcept
    : impl_(std::move(impl)) {}
Platform::Platform(Platform&& other) noexcept = default;
Platform& Platform::operator=(Platform&& other) noexcept {
    if (this != &other) {
        assert_destroyable(impl_);
        impl_ = std::move(other.impl_);
    }
    return *this;
}
Platform::~Platform() {
    assert_destroyable(impl_);
}

Result<Window> Platform::create_window(const WindowDesc& desc) {
    detail::PlatformImpl& impl = checked(impl_);
    if (Result<void> valid = detail::validate(desc); !valid) {
        return std::unexpected{std::move(valid.error())};
    }
    return detail::engine::create_window(impl, impl.core.next_window_id(), desc)
        .transform([](std::unique_ptr<detail::WindowImpl> window) { return Window{std::move(window)}; });
}

std::vector<Monitor> Platform::monitors() const {
    return detail::engine::monitors(checked(impl_));
}

std::optional<std::string> Platform::clipboard_text() const {
    return detail::engine::clipboard_text(checked(impl_));
}

void Platform::set_clipboard_text(std::string_view text) {
    detail::engine::set_clipboard_text(checked(impl_), text);
}

void Platform::poll() {
    detail::PlatformImpl& impl = checked(impl_);
    detail::engine::poll(impl);
    impl.core.events.publish();
}

void Platform::wait() {
    platform::wait(checked(impl_), std::nullopt);
}

void Platform::wait_for(float seconds) {
    BYTEE_PLATFORM_ASSERT(std::isfinite(seconds) && seconds >= 0.0f, "wait of {} s: must be finite and not negative",
                          seconds);
    platform::wait(checked(impl_), seconds);
}

void Platform::wake() noexcept {
    BYTEE_PLATFORM_ASSERT(impl_ != nullptr, "the platform was moved from");
    detail::engine::wake(*impl_);
}

std::span<const Event> Platform::events() const noexcept {
    return checked(impl_).core.events.published();
}

} // namespace bytee::platform
