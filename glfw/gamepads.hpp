#pragma once

// Gamepads on GLFW, which has no callbacks for them: every poll reads each one and compares it with the last poll.

#include "glfw.hpp"

#include <bytee/math/vec.hpp>
#include <bytee/platform/detail/platform_core.hpp>
#include <bytee/platform/ids.hpp>
#include <bytee/platform/key.hpp>

#include <array>
#include <cstddef>
#include <optional>

namespace bytee::platform::detail {

// What a gamepad's buttons, sticks and triggers are at one moment, in our terms. Default: at rest.
struct GamepadReading {
    std::array<bool, k_gamepad_button_count> buttons{};
    std::array<math::Vec2, k_gamepad_stick_count> sticks{};
    std::array<float, k_gamepad_trigger_count> triggers{};
};

[[nodiscard]] GamepadReading to_reading(const GLFWgamepadstate& state) noexcept;

// The gamepad in one of GLFW's slots.
class GamepadSlot {
private:
    std::optional<GamepadId> id_; // none: nothing connected
    GamepadReading last_;

public:
    // Queues what changed since the last update. `reading`: none when nothing is connected.
    void update(PlatformCore& platform, const std::optional<GamepadReading>& reading) noexcept;
};

class GamepadSlots {
private:
    std::array<GamepadSlot, std::size_t{GLFW_JOYSTICK_LAST} + 1> slots_;

public:
    // Devices that GLFW does not know as gamepads (flight sticks, wheels) are left out.
    void poll(PlatformCore& platform) noexcept;
};

} // namespace bytee::platform::detail
