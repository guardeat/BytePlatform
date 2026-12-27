// What GLFW's input callbacks become. The null platform has no keyboard or mouse, so the tests call the callbacks that
// the library installed, as GLFW would.

#include "scene.hpp"

#include <doctest/doctest.h>

#include <vector>

namespace platform = bytee::platform;
using bytee::math::Vec2;
using bytee::tests::Scene;
using platform::Event;
using platform::Key;
using platform::MouseButton;

namespace {

// Calls the callback that `set` (glfwSetKeyCallback, ...) has installed; GLFW hands it out only in exchange.
template <class Callback_, class... Args_>
void call(Callback_ (*set)(GLFWwindow*, Callback_), GLFWwindow* window, Args_... args) {
    const Callback_ callback = set(window, nullptr);
    set(window, callback);
    REQUIRE(callback != nullptr);
    callback(window, args...);
}

} // namespace

TEST_CASE("Key presses, repeats and releases") {
    Scene scene;
    const platform::WindowId id = scene.window.id();
    call(glfwSetKeyCallback, scene.glfw(), GLFW_KEY_W, 13, GLFW_PRESS, 0);
    call(glfwSetKeyCallback, scene.glfw(), GLFW_KEY_W, 13, GLFW_REPEAT, 0);
    call(glfwSetKeyCallback, scene.glfw(), GLFW_KEY_W, 13, GLFW_RELEASE, 0);
    call(glfwSetKeyCallback, scene.glfw(), GLFW_KEY_UNKNOWN, 200, GLFW_PRESS, 0);
    CHECK(scene.next_events() ==
          std::vector<Event>{platform::KeyPressed{.window = id, .key = Key::W, .scancode = 13},
                             platform::KeyPressed{.window = id, .key = Key::W, .scancode = 13, .repeat = true},
                             platform::KeyReleased{.window = id, .key = Key::W, .scancode = 13},
                             platform::KeyPressed{.window = id, .scancode = 200}});
}

TEST_CASE("Text is characters, also beyond 16 bits") {
    Scene scene;
    const platform::WindowId id = scene.window.id();
    call(glfwSetCharCallback, scene.glfw(), 0x11Fu);   // ğ
    call(glfwSetCharCallback, scene.glfw(), 0x1F600u); // an emoji
    CHECK(scene.next_events() == std::vector<Event>{platform::TextEntered{.window = id, .character = U'\u011F'},
                                                    platform::TextEntered{.window = id, .character = U'\U0001F600'}});
}

TEST_CASE("Mouse buttons; those without a name are left out") {
    Scene scene;
    const platform::WindowId id = scene.window.id();
    call(glfwSetMouseButtonCallback, scene.glfw(), GLFW_MOUSE_BUTTON_RIGHT, GLFW_PRESS, 0);
    call(glfwSetMouseButtonCallback, scene.glfw(), GLFW_MOUSE_BUTTON_8, GLFW_PRESS, 0);
    call(glfwSetMouseButtonCallback, scene.glfw(), GLFW_MOUSE_BUTTON_RIGHT, GLFW_RELEASE, 0);
    CHECK(scene.next_events() ==
          std::vector<Event>{platform::MouseButtonPressed{.window = id, .button = MouseButton::Right},
                             platform::MouseButtonReleased{.window = id, .button = MouseButton::Right}});
}

TEST_CASE("Scrolling right and up is positive") {
    Scene scene;
    call(glfwSetScrollCallback, scene.glfw(), -1.0, 2.0); // GLFW: x is negative to the right
    CHECK(scene.next_events() ==
          std::vector<Event>{platform::MouseScrolled{.window = scene.window.id(), .scroll = {1.0f, 2.0f}}});
}

TEST_CASE("Mouse motion is the way between positions, and coming back into the window is none") {
    Scene scene;
    platform::Input input;
    const auto move_to = [&scene](double x, double y) { call(glfwSetCursorPosCallback, scene.glfw(), x, y); };
    const auto next_motion = [&scene, &input] {
        scene.platform.poll();
        input.update(scene.platform.events());
        return input.mouse.motion();
    };
    move_to(100.0, 100.0);
    CHECK(next_motion() == Vec2{});
    move_to(110.0, 95.0);
    move_to(111.0, 95.0);
    CHECK(next_motion() == Vec2{11.0f, -5.0f});
    CHECK(input.mouse.position() == Vec2{111.0f, 95.0f});

    call(glfwSetCursorEnterCallback, scene.glfw(), GLFW_FALSE);
    CHECK(scene.next_events() == std::vector<Event>{platform::MouseLeft{scene.window.id()}});
    call(glfwSetCursorEnterCallback, scene.glfw(), GLFW_TRUE);
    move_to(600.0, 400.0);
    CHECK(next_motion() == Vec2{});
    CHECK(input.mouse.position() == Vec2{600.0f, 400.0f});
}

TEST_CASE("Capturing and freeing the cursor makes no motion") {
    Scene scene;
    platform::Input input;
    const auto move_by = [&scene](double x, double y) {
        double from_x = 0.0;
        double from_y = 0.0;
        glfwGetCursorPos(scene.glfw(), &from_x, &from_y);
        call(glfwSetCursorPosCallback, scene.glfw(), from_x + x, from_y + y);
    };
    call(glfwSetCursorPosCallback, scene.glfw(), 5000.0, 5000.0); // far from where the mode change puts it
    scene.window.set_cursor_captured(true);
    scene.platform.poll();
    move_by(3.0, 4.0);
    scene.platform.poll();
    input.update(scene.platform.events());
    CHECK(input.mouse.motion() == Vec2{3.0f, 4.0f});

    call(glfwSetCursorEnterCallback, scene.glfw(), GLFW_FALSE); // means nothing while captured
    move_by(4.0, 4.0);
    scene.platform.poll();
    input.update(scene.platform.events());
    CHECK(input.mouse.motion() == Vec2{1.0f, 0.0f});

    scene.window.set_cursor_captured(false);
    move_by(0.0, 0.0);
    scene.platform.poll();
    input.update(scene.platform.events());
    CHECK(input.mouse.motion() == Vec2{});
}
