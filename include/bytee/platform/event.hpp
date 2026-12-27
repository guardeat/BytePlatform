#pragma once

// Events: what happened, as plain data. An Event owns no memory and can be copied anywhere (another thread, a file).
//
//   for (const Event& event : events) {
//       if (const auto* resized = std::get_if<WindowResized>(&event)) {
//           swapchain.resize(resized->framebuffer.width, resized->framebuffer.height);
//       }
//   }

#include <bytee/math/vec.hpp>
#include <bytee/platform/ids.hpp>
#include <bytee/platform/key.hpp>
#include <bytee/platform/size.hpp>

#include <cstdint>
#include <optional>
#include <type_traits>
#include <variant>

namespace bytee::platform {

// --- Windows ---

// The user asked to close the window; it stays open until its owner destroys it.
struct WindowCloseRequested {
    WindowId window;
    friend bool operator==(const WindowCloseRequested&, const WindowCloseRequested&) = default;
};

struct WindowResized {
    WindowId window;
    Size size;        // points
    Size framebuffer; // pixels; zero while minimized on some systems
    friend bool operator==(const WindowResized&, const WindowResized&) = default;
};

// The window moved to a screen with another scale, or the user changed it.
struct WindowScaleChanged {
    WindowId window;
    float scale = 1.0f;
    friend bool operator==(const WindowScaleChanged&, const WindowScaleChanged&) = default;
};

struct WindowFocused {
    WindowId window;
    friend bool operator==(const WindowFocused&, const WindowFocused&) = default;
};

// The keyboard now belongs to another window or program: releases are no longer reported to this one.
struct WindowUnfocused {
    WindowId window;
    friend bool operator==(const WindowUnfocused&, const WindowUnfocused&) = default;
};

struct WindowMinimized {
    WindowId window;
    friend bool operator==(const WindowMinimized&, const WindowMinimized&) = default;
};

struct WindowRestored {
    WindowId window;
    friend bool operator==(const WindowRestored&, const WindowRestored&) = default;
};

// --- Keyboard ---

struct KeyPressed {
    WindowId window;
    std::optional<Key> key;    // none: a key without a name here (media keys, ...)
    std::int32_t scancode = 0; // the system's own number of the key, named or not
    bool repeat = false;       // sent again because the key is held (for text editing)
    friend bool operator==(const KeyPressed&, const KeyPressed&) = default;
};

struct KeyReleased {
    WindowId window;
    std::optional<Key> key;
    std::int32_t scancode = 0;
    friend bool operator==(const KeyReleased&, const KeyReleased&) = default;
};

// One typed character, after the keyboard layout, Shift and dead keys. Longer text is several events.
struct TextEntered {
    WindowId window;
    char32_t character = U'\0';
    friend bool operator==(const TextEntered&, const TextEntered&) = default;
};

// --- Mouse ---

struct MouseMoved {
    WindowId window;
    math::Vec2 position; // points from the window's top left, y down; without limits while the cursor is captured
    math::Vec2 motion;   // since the last MouseMoved: right and down are positive
    friend bool operator==(const MouseMoved&, const MouseMoved&) = default;
};

// The cursor left the window; the next MouseMoved says where it is back. Not while the cursor is captured.
struct MouseLeft {
    WindowId window;
    friend bool operator==(const MouseLeft&, const MouseLeft&) = default;
};

struct MouseButtonPressed {
    WindowId window;
    MouseButton button = MouseButton::Left;
    friend bool operator==(const MouseButtonPressed&, const MouseButtonPressed&) = default;
};

struct MouseButtonReleased {
    WindowId window;
    MouseButton button = MouseButton::Left;
    friend bool operator==(const MouseButtonReleased&, const MouseButtonReleased&) = default;
};

struct MouseScrolled {
    WindowId window;
    math::Vec2 scroll; // wheel notches, fractions on trackpads: right and up are positive
    friend bool operator==(const MouseScrolled&, const MouseScrolled&) = default;
};

// --- Gamepads ---

struct GamepadConnected {
    GamepadId gamepad;
    friend bool operator==(const GamepadConnected&, const GamepadConnected&) = default;
};

struct GamepadDisconnected {
    GamepadId gamepad;
    friend bool operator==(const GamepadDisconnected&, const GamepadDisconnected&) = default;
};

struct GamepadButtonPressed {
    GamepadId gamepad;
    GamepadButton button = GamepadButton::South;
    friend bool operator==(const GamepadButtonPressed&, const GamepadButtonPressed&) = default;
};

struct GamepadButtonReleased {
    GamepadId gamepad;
    GamepadButton button = GamepadButton::South;
    friend bool operator==(const GamepadButtonReleased&, const GamepadButtonReleased&) = default;
};

struct GamepadStickMoved {
    GamepadId gamepad;
    GamepadStick stick = GamepadStick::Left;
    math::Vec2 position; // each axis in [-1, 1]: right and up are positive; no dead zone applied
    friend bool operator==(const GamepadStickMoved&, const GamepadStickMoved&) = default;
};

struct GamepadTriggerMoved {
    GamepadId gamepad;
    GamepadTrigger trigger = GamepadTrigger::Left;
    float position = 0.0f; // [0, 1], 0: released
    friend bool operator==(const GamepadTriggerMoved&, const GamepadTriggerMoved&) = default;
};

// --- The queue ---

// More happened than the event queue holds: `count` events after the ones before this are missing.
struct EventsLost {
    std::uint32_t count = 0;
    friend bool operator==(const EventsLost&, const EventsLost&) = default;
};

using Event =
    std::variant<WindowCloseRequested, WindowResized, WindowScaleChanged, WindowFocused, WindowUnfocused,
                 WindowMinimized, WindowRestored, KeyPressed, KeyReleased, TextEntered, MouseMoved, MouseLeft,
                 MouseButtonPressed, MouseButtonReleased, MouseScrolled, GamepadConnected, GamepadDisconnected,
                 GamepadButtonPressed, GamepadButtonReleased, GamepadStickMoved, GamepadTriggerMoved, EventsLost>;

static_assert(std::is_trivially_copyable_v<Event>);

} // namespace bytee::platform
