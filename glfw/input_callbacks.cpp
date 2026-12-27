// The callbacks through which GLFW tells about the keyboard, text and the mouse.

#include "key_map.hpp"
#include "platform_impl.hpp"

#include <cstdint>

namespace bytee::platform::detail {

namespace {

void push(const WindowImpl& impl, const Event& event) noexcept {
    impl.core.platform().events.push(event);
}

void on_key(GLFWwindow* window, int key, int scancode, int action, int) {
    const WindowImpl& impl = impl_of(window);
    const auto code = static_cast<std::int32_t>(scancode);
    if (action == GLFW_RELEASE) {
        push(impl, KeyReleased{.window = impl.core.id(), .key = to_key(key), .scancode = code});
    } else {
        push(impl,
             KeyPressed{
                 .window = impl.core.id(), .key = to_key(key), .scancode = code, .repeat = action == GLFW_REPEAT});
    }
}

void on_character(GLFWwindow* window, unsigned int character) {
    const WindowImpl& impl = impl_of(window);
    push(impl, TextEntered{.window = impl.core.id(), .character = static_cast<char32_t>(character)});
}

void on_mouse_button(GLFWwindow* window, int button, int action, int) {
    const WindowImpl& impl = impl_of(window);
    const std::optional<MouseButton> named = to_mouse_button(button);
    if (!named) {
        return;
    }
    if (action == GLFW_RELEASE) {
        push(impl, MouseButtonReleased{.window = impl.core.id(), .button = *named});
    } else {
        push(impl, MouseButtonPressed{.window = impl.core.id(), .button = *named});
    }
}

void on_cursor_position(GLFWwindow* window, double x, double y) {
    WindowImpl& impl = impl_of(window);
    push(impl, MouseMoved{.window = impl.core.id(),
                          .position = {.x = static_cast<float>(x), .y = static_cast<float>(y)},
                          .motion = impl.cursor.move(x, y)});
}

void on_cursor_enter(GLFWwindow* window, int entered) {
    WindowImpl& impl = impl_of(window);
    if (entered != GLFW_TRUE && !impl.core.cursor_captured) { // a captured cursor has no place to leave
        impl.cursor.lose();
        push(impl, MouseLeft{impl.core.id()});
    }
}

// GLFW's x is positive to the left (as if moving the content), on every system.
void on_scroll(GLFWwindow* window, double x, double y) {
    const WindowImpl& impl = impl_of(window);
    push(impl, MouseScrolled{.window = impl.core.id(),
                             .scroll = {.x = static_cast<float>(0.0 - x), .y = static_cast<float>(y)}});
}

} // namespace

void set_input_callbacks(GLFWwindow* window) noexcept {
    glfwSetKeyCallback(window, on_key);
    glfwSetCharCallback(window, on_character);
    glfwSetMouseButtonCallback(window, on_mouse_button);
    glfwSetCursorPosCallback(window, on_cursor_position);
    glfwSetCursorEnterCallback(window, on_cursor_enter);
    glfwSetScrollCallback(window, on_scroll);
}

} // namespace bytee::platform::detail
