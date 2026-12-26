#include "gamepads.hpp"

#include <algorithm>
#include <utility>

namespace bytee::platform::detail {

namespace {

struct ButtonMapping {
    GamepadButton button;
    int glfw;
};
constexpr std::array k_buttons{
    ButtonMapping{GamepadButton::South, GLFW_GAMEPAD_BUTTON_A},
    ButtonMapping{GamepadButton::East, GLFW_GAMEPAD_BUTTON_B},
    ButtonMapping{GamepadButton::West, GLFW_GAMEPAD_BUTTON_X},
    ButtonMapping{GamepadButton::North, GLFW_GAMEPAD_BUTTON_Y},
    ButtonMapping{GamepadButton::LeftShoulder, GLFW_GAMEPAD_BUTTON_LEFT_BUMPER},
    ButtonMapping{GamepadButton::RightShoulder, GLFW_GAMEPAD_BUTTON_RIGHT_BUMPER},
    ButtonMapping{GamepadButton::Back, GLFW_GAMEPAD_BUTTON_BACK},
    ButtonMapping{GamepadButton::Start, GLFW_GAMEPAD_BUTTON_START},
    ButtonMapping{GamepadButton::Guide, GLFW_GAMEPAD_BUTTON_GUIDE},
    ButtonMapping{GamepadButton::LeftStick, GLFW_GAMEPAD_BUTTON_LEFT_THUMB},
    ButtonMapping{GamepadButton::RightStick, GLFW_GAMEPAD_BUTTON_RIGHT_THUMB},
    ButtonMapping{GamepadButton::DpadUp, GLFW_GAMEPAD_BUTTON_DPAD_UP},
    ButtonMapping{GamepadButton::DpadRight, GLFW_GAMEPAD_BUTTON_DPAD_RIGHT},
    ButtonMapping{GamepadButton::DpadDown, GLFW_GAMEPAD_BUTTON_DPAD_DOWN},
    ButtonMapping{GamepadButton::DpadLeft, GLFW_GAMEPAD_BUTTON_DPAD_LEFT},
};
static_assert(k_buttons.size() == k_gamepad_button_count);

// GLFW's y is positive downwards.
math::Vec2 to_stick(float x, float y) noexcept {
    return {.x = std::clamp(x, -1.0f, 1.0f), .y = std::clamp(0.0f - y, -1.0f, 1.0f)};
}

// GLFW's triggers go from -1 (released) to 1.
float to_trigger(float axis) noexcept {
    return std::clamp((axis + 1.0f) * 0.5f, 0.0f, 1.0f);
}

void push_changes(EventQueue& events, GamepadId id, const GamepadReading& last, const GamepadReading& now) noexcept {
    for (std::size_t i = 0; i < now.buttons.size(); ++i) {
        if (now.buttons[i] != last.buttons[i]) {
            const auto button = static_cast<GamepadButton>(i);
            events.push(now.buttons[i] ? Event{GamepadButtonPressed{.gamepad = id, .button = button}}
                                       : Event{GamepadButtonReleased{.gamepad = id, .button = button}});
        }
    }
    for (std::size_t i = 0; i < now.sticks.size(); ++i) {
        if (now.sticks[i] != last.sticks[i]) {
            events.push(
                GamepadStickMoved{.gamepad = id, .stick = static_cast<GamepadStick>(i), .position = now.sticks[i]});
        }
    }
    for (std::size_t i = 0; i < now.triggers.size(); ++i) {
        if (now.triggers[i] != last.triggers[i]) {
            events.push(GamepadTriggerMoved{
                .gamepad = id, .trigger = static_cast<GamepadTrigger>(i), .position = now.triggers[i]});
        }
    }
}

} // namespace

GamepadReading to_reading(const GLFWgamepadstate& state) noexcept {
    GamepadReading reading;
    for (const ButtonMapping& mapping : k_buttons) {
        reading.buttons[std::to_underlying(mapping.button)] = state.buttons[mapping.glfw] == GLFW_PRESS;
    }
    reading.sticks[std::to_underlying(GamepadStick::Left)] =
        to_stick(state.axes[GLFW_GAMEPAD_AXIS_LEFT_X], state.axes[GLFW_GAMEPAD_AXIS_LEFT_Y]);
    reading.sticks[std::to_underlying(GamepadStick::Right)] =
        to_stick(state.axes[GLFW_GAMEPAD_AXIS_RIGHT_X], state.axes[GLFW_GAMEPAD_AXIS_RIGHT_Y]);
    reading.triggers[std::to_underlying(GamepadTrigger::Left)] = to_trigger(state.axes[GLFW_GAMEPAD_AXIS_LEFT_TRIGGER]);
    reading.triggers[std::to_underlying(GamepadTrigger::Right)] =
        to_trigger(state.axes[GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER]);
    return reading;
}

void GamepadSlot::update(PlatformCore& platform, const std::optional<GamepadReading>& reading) noexcept {
    if (!reading) {
        if (id_) {
            platform.events.push(GamepadDisconnected{*id_});
            id_.reset();
        }
        return;
    }
    if (!id_) {
        id_ = platform.next_gamepad_id();
        last_ = GamepadReading{}; // what is held while connecting is reported as a change
        platform.events.push(GamepadConnected{*id_});
    }
    push_changes(platform.events, *id_, last_, *reading);
    last_ = *reading;
}

void GamepadSlots::poll(PlatformCore& platform) noexcept {
    for (std::size_t i = 0; i < slots_.size(); ++i) {
        GLFWgamepadstate state{};
        const bool connected = glfwGetGamepadState(static_cast<int>(i), &state) == GLFW_TRUE;
        slots_[i].update(platform, connected ? std::optional{to_reading(state)} : std::nullopt);
    }
}

} // namespace bytee::platform::detail
