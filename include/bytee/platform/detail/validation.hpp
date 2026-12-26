#pragma once

// Whether descriptions are possible, decided once for every implementation.

#include <bytee/platform/error.hpp>
#include <bytee/platform/platform.hpp>
#include <bytee/platform/window.hpp>

namespace bytee::platform::detail {

[[nodiscard]] Result<void> validate(const PlatformDesc& desc);
[[nodiscard]] Result<void> validate(const WindowDesc& desc);

} // namespace bytee::platform::detail
