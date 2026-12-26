// gamepad.hpp: gamepads from events, connecting and disconnecting, the dead zone.

#include <bytee/platform/bytee_platform.hpp>

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <cstdint>

namespace platform = bytee::platform;
using bytee::math::Vec2;
using platform::Event;
using platform::GamepadButton;
using platform::GamepadId;
using platform::GamepadStick;
using platform::GamepadTrigger;

TEST_CASE("A gamepad's buttons, sticks and triggers follow its events") {
    platform::Input input;
    const GamepadId id{1};
    input.update(std::array<Event, 4>{
        platform::GamepadConnected{id}, platform::GamepadButtonPressed{.gamepad = id, .button = GamepadButton::South},
        platform::GamepadStickMoved{.gamepad = id, .stick = GamepadStick::Right, .position = {0.5f, -1.0f}},
        platform::GamepadTriggerMoved{.gamepad = id, .trigger = GamepadTrigger::Left, .position = 0.25f}});

    const platform::Gamepad* gamepad = input.gamepads.find(id);
    REQUIRE(gamepad != nullptr);
    CHECK(gamepad->pressed(GamepadButton::South));
    CHECK(gamepad->down(GamepadButton::South));
    CHECK(gamepad->stick(GamepadStick::Right) == Vec2{0.5f, -1.0f});
    CHECK(gamepad->stick(GamepadStick::Left) == Vec2{});
    CHECK(gamepad->trigger(GamepadTrigger::Left) == 0.25f);
    CHECK(gamepad->trigger(GamepadTrigger::Right) == 0.0f);

    input.update({});
    CHECK_FALSE(gamepad->pressed(GamepadButton::South));
    CHECK(gamepad->down(GamepadButton::South));
    CHECK(gamepad->stick(GamepadStick::Right) == Vec2{0.5f, -1.0f}); // stays until it moves

    input.update(std::array<Event, 1>{platform::GamepadButtonReleased{.gamepad = id, .button = GamepadButton::South}});
    CHECK(gamepad->released(GamepadButton::South));
}

TEST_CASE("Disconnecting removes a gamepad and keeps the order of the others") {
    platform::Input input;
    input.update(
        std::array<Event, 4>{platform::GamepadConnected{GamepadId{1}}, platform::GamepadConnected{GamepadId{2}},
                             platform::GamepadConnected{GamepadId{3}},
                             platform::GamepadButtonPressed{.gamepad = GamepadId{3}, .button = GamepadButton::East}});
    CHECK(input.gamepads.size() == 3);

    input.update(std::array<Event, 1>{platform::GamepadDisconnected{GamepadId{1}}});
    REQUIRE(input.gamepads.size() == 2);
    CHECK(input.gamepads.find(GamepadId{1}) == nullptr);
    CHECK(input.gamepads.all()[0].id() == GamepadId{2});
    CHECK(input.gamepads.all()[1].id() == GamepadId{3});
    CHECK(input.gamepads.all()[1].down(GamepadButton::East));

    input.update(std::array<Event, 1>{platform::GamepadDisconnected{GamepadId{1}}}); // not there: ignored
    CHECK(input.gamepads.size() == 2);
}

TEST_CASE("A gamepad connected in another's place starts at rest") {
    platform::Input input;
    input.update(
        std::array<Event, 3>{platform::GamepadButtonPressed{.gamepad = GamepadId{1}, .button = GamepadButton::Start},
                             platform::GamepadDisconnected{GamepadId{1}}, platform::GamepadConnected{GamepadId{2}}});
    REQUIRE(input.gamepads.find(GamepadId{2}) != nullptr);
    CHECK_FALSE(input.gamepads.find(GamepadId{2})->down(GamepadButton::Start));
}

TEST_CASE("Any event of an unknown gamepad connects it") {
    platform::Input input;
    input.update(std::array<Event, 1>{
        platform::GamepadTriggerMoved{.gamepad = GamepadId{4}, .trigger = GamepadTrigger::Right, .position = 1.0f}});
    REQUIRE(input.gamepads.size() == 1);
    CHECK(input.gamepads.find(GamepadId{4})->trigger(GamepadTrigger::Right) == 1.0f);
}

TEST_CASE("Gamepads beyond the capacity are ignored") {
    platform::Input input;
    constexpr auto k_capacity = static_cast<std::uint32_t>(platform::Gamepads::k_capacity);
    for (std::uint32_t i = 1; i <= k_capacity; ++i) {
        input.apply(platform::GamepadConnected{GamepadId{i}});
    }
    const GamepadId extra{k_capacity + 1};
    input.apply(platform::GamepadConnected{extra});
    input.apply(platform::GamepadButtonPressed{.gamepad = extra, .button = GamepadButton::South});
    CHECK(input.gamepads.size() == platform::Gamepads::k_capacity);
    CHECK(input.gamepads.find(extra) == nullptr);

    std::size_t visited = 0;
    for (const platform::Gamepad& gamepad : input.gamepads) {
        CHECK_FALSE(gamepad.down(GamepadButton::South));
        ++visited;
    }
    CHECK(visited == platform::Gamepads::k_capacity);
}

TEST_CASE("The dead zone removes noise at rest and still reaches the full range") {
    CHECK(platform::apply_dead_zone({}, 0.2f) == Vec2{});
    CHECK(platform::apply_dead_zone({0.1f, -0.1f}, 0.2f) == Vec2{});
    CHECK(platform::apply_dead_zone({0.2f, 0.0f}, 0.2f) == Vec2{});

    const Vec2 half = platform::apply_dead_zone({0.0f, 0.6f}, 0.2f);
    CHECK(half.x == 0.0f);
    CHECK(half.y == doctest::Approx(0.5f));

    CHECK(platform::apply_dead_zone({-1.0f, 0.0f}, 0.2f).x == doctest::Approx(-1.0f));

    // A square gamepad reaches (1, 1): the direction stays, the length is limited.
    const Vec2 corner = platform::apply_dead_zone({1.0f, 1.0f}, 0.2f);
    CHECK(corner.x == doctest::Approx(corner.y));
    CHECK(bytee::math::length(corner) == doctest::Approx(1.0f));

    CHECK(platform::apply_dead_zone({0.3f, 0.0f}, 0.0f).x == doctest::Approx(0.3f));
}
