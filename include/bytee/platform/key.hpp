#pragma once

// What can be held down: keys, mouse buttons, gamepad buttons; and what a gamepad moves: sticks and triggers.
//
// A Key is a place on the keyboard, named by what a US keyboard has there: Key::W is the same place on every layout,
// whatever is printed on it. Typed characters are text (TextEntered in event.hpp).

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>

namespace bytee::platform {

enum class Key : std::uint8_t {
    // clang-format off
    A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
    Digit0, Digit1, Digit2, Digit3, Digit4, Digit5, Digit6, Digit7, Digit8, Digit9,
    GraveAccent, Minus, Equal, LeftBracket, RightBracket, Backslash, Semicolon, Apostrophe, Comma, Period, Slash,
    IntlBackslash, // next to the left Shift on ISO keyboards; US keyboards do not have it
    Escape, Enter, Tab, Backspace, Space,
    Insert, Delete, Home, End, PageUp, PageDown,
    Left, Right, Up, Down,
    CapsLock, ScrollLock, NumLock, PrintScreen, Pause, Menu,
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
    F13, F14, F15, F16, F17, F18, F19, F20, F21, F22, F23, F24,
    Keypad0, Keypad1, Keypad2, Keypad3, Keypad4, Keypad5, Keypad6, Keypad7, Keypad8, Keypad9,
    KeypadDecimal, KeypadDivide, KeypadMultiply, KeypadSubtract, KeypadAdd, KeypadEnter, KeypadEqual,
    LeftShift, LeftControl, LeftAlt, LeftSuper, // Super: Command on macOS, the Windows key on Windows
    RightShift, RightControl, RightAlt, RightSuper, // RightSuper stays last (k_key_count)
    // clang-format on
};

enum class MouseButton : std::uint8_t {
    Left,
    Right,
    Middle,
    Back,    // the side buttons
    Forward, // stays last (k_mouse_button_count)
};

// Named by place, like keys: South is A on an Xbox gamepad and Cross on a PlayStation one.
enum class GamepadButton : std::uint8_t {
    South,
    East,
    West,
    North,
    LeftShoulder,
    RightShoulder,
    Back, // View, Share
    Start,
    Guide,     // the logo button
    LeftStick, // pressing the stick
    RightStick,
    DpadUp,
    DpadRight,
    DpadDown,
    DpadLeft, // stays last (k_gamepad_button_count)
};

enum class GamepadStick : std::uint8_t {
    Left,
    Right, // stays last (k_gamepad_stick_count)
};

enum class GamepadTrigger : std::uint8_t {
    Left,
    Right, // stays last (k_gamepad_trigger_count)
};

inline constexpr std::size_t k_key_count = std::to_underlying(Key::RightSuper) + std::size_t{1};
inline constexpr std::size_t k_mouse_button_count = std::to_underlying(MouseButton::Forward) + std::size_t{1};
inline constexpr std::size_t k_gamepad_button_count = std::to_underlying(GamepadButton::DpadLeft) + std::size_t{1};
inline constexpr std::size_t k_gamepad_stick_count = std::to_underlying(GamepadStick::Right) + std::size_t{1};
inline constexpr std::size_t k_gamepad_trigger_count = std::to_underlying(GamepadTrigger::Right) + std::size_t{1};

// The enumerator's name ("LeftShift"): for logs and settings, not translated.
[[nodiscard]] std::string_view to_string(Key key) noexcept;
[[nodiscard]] std::string_view to_string(MouseButton button) noexcept;
[[nodiscard]] std::string_view to_string(GamepadButton button) noexcept;
[[nodiscard]] std::string_view to_string(GamepadStick stick) noexcept;
[[nodiscard]] std::string_view to_string(GamepadTrigger trigger) noexcept;

} // namespace bytee::platform
