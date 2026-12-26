#pragma once

// Strong ids for what events name: windows and gamepads, and for monitors. Every window opened and every gamepad or
// monitor connected gets a new id; ids are never reused, so an old id never names something newer. A
// default-constructed id is invalid.

#include <compare>
#include <cstdint>

namespace bytee::platform {

template <class Tag_>
class Id {
private:
    std::uint32_t value_ = 0;

public:
    constexpr Id() noexcept = default;
    // For implementations and tests: 0 is the invalid id.
    explicit constexpr Id(std::uint32_t value) noexcept
        : value_(value) {}

    [[nodiscard]] constexpr std::uint32_t value() const noexcept { return value_; }
    [[nodiscard]] constexpr bool is_valid() const noexcept { return value_ != 0; }

    friend constexpr bool operator==(Id, Id) noexcept = default;
    friend constexpr auto operator<=>(Id, Id) noexcept = default;
};

struct WindowTag {};
struct GamepadTag {};
struct MonitorTag {};

using WindowId = Id<WindowTag>;
using GamepadId = Id<GamepadTag>;
using MonitorId = Id<MonitorTag>;

} // namespace bytee::platform
