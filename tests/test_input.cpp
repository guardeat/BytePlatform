// input.hpp: keyboard and mouse state from events, frames, lost focus and lost events.

#include <bytee/platform/bytee_platform.hpp>

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <optional>

namespace platform = bytee::platform;
using bytee::math::Vec2;
using platform::Event;
using platform::Key;
using platform::MouseButton;

namespace {

constexpr platform::WindowId k_window{1};

Event press(Key key) {
    return platform::KeyPressed{.window = k_window, .key = key};
}
Event release(Key key) {
    return platform::KeyReleased{.window = k_window, .key = key};
}

} // namespace

TEST_CASE("A key is pressed for one frame, down while held and released for one frame") {
    platform::Input input;
    CHECK_FALSE(input.keyboard.down(Key::W));

    input.update(std::array{press(Key::W)});
    CHECK(input.keyboard.pressed(Key::W));
    CHECK(input.keyboard.down(Key::W));
    CHECK_FALSE(input.keyboard.released(Key::W));
    CHECK_FALSE(input.keyboard.down(Key::S));

    input.update({});
    CHECK_FALSE(input.keyboard.pressed(Key::W));
    CHECK(input.keyboard.down(Key::W));

    input.update(std::array{release(Key::W)});
    CHECK(input.keyboard.released(Key::W));
    CHECK_FALSE(input.keyboard.down(Key::W));

    input.update({});
    CHECK_FALSE(input.keyboard.released(Key::W));
}

TEST_CASE("A key tapped within one frame is pressed and released, not down") {
    platform::Input input;
    input.update(std::array{press(Key::Space), release(Key::Space)});
    CHECK(input.keyboard.pressed(Key::Space));
    CHECK(input.keyboard.released(Key::Space));
    CHECK_FALSE(input.keyboard.down(Key::Space));
}

TEST_CASE("A key released and pressed again within one frame is all three") {
    platform::Input input;
    input.update(std::array{press(Key::Space)});
    input.update(std::array{release(Key::Space), press(Key::Space)});
    CHECK(input.keyboard.pressed(Key::Space));
    CHECK(input.keyboard.released(Key::Space));
    CHECK(input.keyboard.down(Key::Space));
}

TEST_CASE("Repeats are not presses, also for a key this input does not know is held") {
    platform::Input input;
    const Event repeat = platform::KeyPressed{.window = k_window, .key = Key::A, .repeat = true};
    input.update(std::array{repeat});
    CHECK_FALSE(input.keyboard.pressed(Key::A));
    CHECK_FALSE(input.keyboard.down(Key::A));

    input.update(std::array{press(Key::A)});
    input.update(std::array{repeat});
    CHECK_FALSE(input.keyboard.pressed(Key::A));
    CHECK(input.keyboard.down(Key::A));
}

TEST_CASE("Releasing a key that is up changes nothing") {
    platform::Input input;
    input.update(std::array{release(Key::A)});
    CHECK_FALSE(input.keyboard.released(Key::A));
}

TEST_CASE("Keys without a name are ignored") {
    platform::Input input;
    input.update(std::array<Event, 2>{platform::KeyPressed{.window = k_window, .key = std::nullopt, .scancode = 200},
                                      platform::KeyReleased{.window = k_window, .key = std::nullopt, .scancode = 200}});
    for (std::size_t i = 0; i < platform::k_key_count; ++i) {
        CHECK_FALSE(input.keyboard.pressed(static_cast<Key>(i)));
    }
}

TEST_CASE("Losing the focus releases keys and mouse buttons, but not gamepads") {
    platform::Input input;
    const platform::GamepadId pad{1};
    input.update(std::array<Event, 3>{
        press(Key::W), platform::MouseButtonPressed{.window = k_window, .button = MouseButton::Left},
        platform::GamepadButtonPressed{.gamepad = pad, .button = platform::GamepadButton::South}});

    input.update(std::array<Event, 1>{platform::WindowUnfocused{k_window}});
    CHECK(input.keyboard.released(Key::W));
    CHECK_FALSE(input.keyboard.down(Key::W));
    CHECK_FALSE(input.keyboard.released(Key::S)); // was not down
    CHECK(input.mouse.released(MouseButton::Left));
    CHECK_FALSE(input.mouse.down(MouseButton::Left));
    REQUIRE(input.gamepads.find(pad) != nullptr);
    CHECK(input.gamepads.find(pad)->down(platform::GamepadButton::South));

    // The late release, reported after coming back, is no second one.
    input.update(std::array{release(Key::W)});
    CHECK_FALSE(input.keyboard.released(Key::W));
}

TEST_CASE("Lost events leave nothing down") {
    platform::Input input;
    const platform::GamepadId pad{1};
    input.update(std::array<Event, 3>{
        press(Key::W), platform::MouseButtonPressed{.window = k_window, .button = MouseButton::Right},
        platform::GamepadStickMoved{.gamepad = pad, .stick = platform::GamepadStick::Left, .position = {1.0f, 0.0f}}});

    input.update(std::array<Event, 1>{platform::EventsLost{.count = 3}});
    CHECK(input.keyboard.released(Key::W));
    CHECK_FALSE(input.keyboard.down(Key::W));
    CHECK_FALSE(input.mouse.down(MouseButton::Right));
    CHECK(input.gamepads.empty());
}

TEST_CASE("Mouse buttons follow the rules of keys") {
    platform::Input input;
    input.update(std::array<Event, 2>{platform::MouseButtonPressed{.window = k_window, .button = MouseButton::Left},
                                      platform::MouseButtonReleased{.window = k_window, .button = MouseButton::Left}});
    CHECK(input.mouse.pressed(MouseButton::Left));
    CHECK(input.mouse.released(MouseButton::Left));
    CHECK_FALSE(input.mouse.down(MouseButton::Left));
    CHECK_FALSE(input.mouse.pressed(MouseButton::Right));
}

TEST_CASE("Mouse motion and scrolling add up within a frame; the position stays") {
    platform::Input input;
    CHECK_FALSE(input.mouse.window().has_value());

    input.update(std::array<Event, 4>{
        platform::MouseMoved{.window = k_window, .position = {10.0f, 20.0f}, .motion = {4.0f, 0.0f}},
        platform::MouseMoved{.window = k_window, .position = {9.0f, 25.0f}, .motion = {-1.0f, 5.0f}},
        platform::MouseScrolled{.window = k_window, .scroll = {0.0f, 1.0f}},
        platform::MouseScrolled{.window = k_window, .scroll = {0.5f, 1.0f}}});
    CHECK(input.mouse.window() == k_window);
    CHECK(input.mouse.position() == Vec2{9.0f, 25.0f});
    CHECK(input.mouse.motion() == Vec2{3.0f, 5.0f});
    CHECK(input.mouse.scroll() == Vec2{0.5f, 2.0f});

    input.update({});
    CHECK(input.mouse.position() == Vec2{9.0f, 25.0f});
    CHECK(input.mouse.motion() == Vec2{});
    CHECK(input.mouse.scroll() == Vec2{});
}

TEST_CASE("begin_frame and apply let a user pass on only some events") {
    platform::Input input;
    const std::array events{press(Key::A), press(Key::B)};
    input.begin_frame();
    for (const Event& event : events) {
        if (event != press(Key::A)) { // a UI took it
            input.apply(event);
        }
    }
    CHECK_FALSE(input.keyboard.down(Key::A));
    CHECK(input.keyboard.down(Key::B));
}

TEST_CASE("A copy of the input is independent") {
    platform::Input input;
    input.update(std::array{press(Key::A)});
    const platform::Input copy = input;
    input.update(std::array{release(Key::A)});
    CHECK(copy.keyboard.down(Key::A));
    CHECK_FALSE(input.keyboard.down(Key::A));
}

TEST_CASE("The mouse is over no window once it left") {
    platform::Input input;
    const platform::WindowId first{1};
    const platform::WindowId second{2};
    input.apply(platform::MouseMoved{.window = first, .position = {5.0f, 6.0f}});
    input.apply(platform::MouseMoved{.window = second, .position = {7.0f, 8.0f}});
    input.apply(platform::MouseLeft{first}); // told late
    CHECK(input.mouse.window() == second);
    input.apply(platform::MouseLeft{second});
    CHECK_FALSE(input.mouse.window().has_value());
}
