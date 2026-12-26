#pragma once

#include <cstdint>

namespace bytee::platform {

// A width and a height, in points or pixels: whoever holds one says which.
struct Size {
    std::uint32_t width = 0;
    std::uint32_t height = 0;

    friend constexpr bool operator==(const Size&, const Size&) noexcept = default;
};

} // namespace bytee::platform
