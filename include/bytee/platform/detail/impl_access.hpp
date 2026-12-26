#pragma once

// How an implementation gets from the API's objects to its own (the functions of scripted.hpp).

#include <bytee/platform/platform.hpp>
#include <bytee/platform/window.hpp>

namespace bytee::platform::detail {

struct ImplAccess {
    [[nodiscard]] static PlatformImpl& get(Platform& platform) noexcept { return *platform.impl_; }
    [[nodiscard]] static const PlatformImpl& get(const Platform& platform) noexcept { return *platform.impl_; }
    [[nodiscard]] static WindowImpl& get(Window& window) noexcept { return *window.impl_; }
    [[nodiscard]] static const WindowImpl& get(const Window& window) noexcept { return *window.impl_; }
};

} // namespace bytee::platform::detail
