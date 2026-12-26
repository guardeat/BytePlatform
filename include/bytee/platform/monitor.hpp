#pragma once

#include <bytee/platform/ids.hpp>
#include <bytee/platform/size.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace bytee::platform {

// A screen, as it was when Platform::monitors listed it: a value that does not follow later changes.
struct Monitor {
    MonitorId id;     // for Window::enter_fullscreen, while it stays connected
    std::string name; // UTF-8, for people: two monitors may share one
    Size size;        // points
    float scale = 1.0f;
    std::optional<std::uint32_t> refresh_rate; // Hz; none: unknown

    friend bool operator==(const Monitor&, const Monitor&) = default;
};

} // namespace bytee::platform
