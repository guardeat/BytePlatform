// gamepads.hpp: from what GLFW reads to events. No device is needed: the tests make the readings.

#include "gamepads.hpp"

#include <bytee/platform/input.hpp>

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <optional>
#include <ranges>
#include <utility>
#include <vector>

namespace platform = bytee::platform;
using bytee::math::Vec2;
using platform::Event;
using platform::GamepadButton;
using platform::GamepadId;
using platform::GamepadStick;
using platform::GamepadTrigger;
using platform::detail::GamepadReading;

namespace {

// As GLFW reports a gamepad nobody touches.
GLFWgamepadstate at_rest() {
    GLFWgamepadstate state{};
    state.axes[GLFW_GAMEPAD_AXIS_LEFT_TRIGGER] = -1.0f;
    state.axes[GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER] = -1.0f;
    return state;
}

struct Scene {
    platform::detail::PlatformCore core{platform::PlatformDesc{}};
    platform::detail::GamepadSlot slot;

    std::vector<Event> connected(const GLFWgamepadstate& state) {
        slot.update(core, platform::detail::to_reading(state));
        return published();
    }
    std::vector<Event> absent() {
        slot.update(core, std::nullopt);
        return published();
    }

private:
    std::vector<Event> published() {
        core.events.publish();
        return core.events.published() | std::ranges::to<std::vector>();
    }
};

} // namespace

TEST_CASE("A gamepad at rest reads as nothing pressed or moved") {
    const GamepadReading reading = platform::detail::to_reading(at_rest());
    CHECK(std::ranges::none_of(reading.buttons, std::identity{}));
    CHECK(reading.sticks == GamepadReading{}.sticks);
    CHECK(reading.triggers == GamepadReading{}.triggers);
}

TEST_CASE("Every GLFW button is another one of ours") {
    std::vector<std::ptrdiff_t> reached;
    for (int button = 0; button <= GLFW_GAMEPAD_BUTTON_LAST; ++button) {
        GLFWgamepadstate state = at_rest();
        state.buttons[button] = GLFW_PRESS;
        const GamepadReading reading = platform::detail::to_reading(state);
        REQUIRE(std::ranges::count(reading.buttons, true) == 1);
        reached.push_back(std::ranges::find(reading.buttons, true) - reading.buttons.begin());
    }
    std::ranges::sort(reached);
    CHECK(std::ranges::adjacent_find(reached) == reached.end());
    CHECK(reached.size() == platform::k_gamepad_button_count);
}

TEST_CASE("Sticks are positive upwards, triggers go from 0 to 1") {
    GLFWgamepadstate state = at_rest();
    state.axes[GLFW_GAMEPAD_AXIS_LEFT_X] = 0.5f;
    state.axes[GLFW_GAMEPAD_AXIS_LEFT_Y] = -1.0f; // GLFW: up
    state.axes[GLFW_GAMEPAD_AXIS_RIGHT_Y] = 0.25f;
    state.axes[GLFW_GAMEPAD_AXIS_LEFT_TRIGGER] = 0.0f;
    state.axes[GLFW_GAMEPAD_AXIS_RIGHT_TRIGGER] = 1.0f;
    const GamepadReading reading = platform::detail::to_reading(state);
    CHECK(reading.sticks[std::to_underlying(GamepadStick::Left)] == Vec2{0.5f, 1.0f});
    CHECK(reading.sticks[std::to_underlying(GamepadStick::Right)] == Vec2{0.0f, -0.25f});
    CHECK(reading.triggers[std::to_underlying(GamepadTrigger::Left)] == 0.5f);
    CHECK(reading.triggers[std::to_underlying(GamepadTrigger::Right)] == 1.0f);
}

TEST_CASE("Only changes are events") {
    Scene scene;
    const GamepadId id{1};
    CHECK(scene.absent().empty());
    CHECK(scene.connected(at_rest()) == std::vector<Event>{platform::GamepadConnected{id}});
    CHECK(scene.connected(at_rest()).empty());

    GLFWgamepadstate state = at_rest();
    state.buttons[GLFW_GAMEPAD_BUTTON_A] = GLFW_PRESS;
    state.axes[GLFW_GAMEPAD_AXIS_RIGHT_X] = 1.0f;
    state.axes[GLFW_GAMEPAD_AXIS_LEFT_TRIGGER] = 1.0f;
    CHECK(scene.connected(state) ==
          std::vector<Event>{
              platform::GamepadButtonPressed{.gamepad = id, .button = GamepadButton::South},
              platform::GamepadStickMoved{.gamepad = id, .stick = GamepadStick::Right, .position = {1.0f, 0.0f}},
              platform::GamepadTriggerMoved{.gamepad = id, .trigger = GamepadTrigger::Left, .position = 1.0f}});
    CHECK(scene.connected(state).empty());

    state.buttons[GLFW_GAMEPAD_BUTTON_A] = GLFW_RELEASE;
    CHECK(scene.connected(state) ==
          std::vector<Event>{platform::GamepadButtonReleased{.gamepad = id, .button = GamepadButton::South}});
}

TEST_CASE("A gamepad plugged in again is a new one, and reports what is held") {
    Scene scene;
    GLFWgamepadstate state = at_rest();
    state.buttons[GLFW_GAMEPAD_BUTTON_START] = GLFW_PRESS;
    static_cast<void>(scene.connected(state));
    CHECK(scene.absent() == std::vector<Event>{platform::GamepadDisconnected{GamepadId{1}}});
    CHECK(scene.absent().empty());
    CHECK(scene.connected(state) ==
          std::vector<Event>{platform::GamepadConnected{GamepadId{2}},
                             platform::GamepadButtonPressed{.gamepad = GamepadId{2}, .button = GamepadButton::Start}});
}
