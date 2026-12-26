#include <bytee/platform/key.hpp>

namespace bytee::platform {

// The names are the enumerators' own; the compiler warns about a missing one.
#define BYTEE_PLATFORM_NAME(type, name)                                                                                \
    case type::name: return #name

std::string_view to_string(Key key) noexcept {
    switch (key) {
        BYTEE_PLATFORM_NAME(Key, A);
        BYTEE_PLATFORM_NAME(Key, B);
        BYTEE_PLATFORM_NAME(Key, C);
        BYTEE_PLATFORM_NAME(Key, D);
        BYTEE_PLATFORM_NAME(Key, E);
        BYTEE_PLATFORM_NAME(Key, F);
        BYTEE_PLATFORM_NAME(Key, G);
        BYTEE_PLATFORM_NAME(Key, H);
        BYTEE_PLATFORM_NAME(Key, I);
        BYTEE_PLATFORM_NAME(Key, J);
        BYTEE_PLATFORM_NAME(Key, K);
        BYTEE_PLATFORM_NAME(Key, L);
        BYTEE_PLATFORM_NAME(Key, M);
        BYTEE_PLATFORM_NAME(Key, N);
        BYTEE_PLATFORM_NAME(Key, O);
        BYTEE_PLATFORM_NAME(Key, P);
        BYTEE_PLATFORM_NAME(Key, Q);
        BYTEE_PLATFORM_NAME(Key, R);
        BYTEE_PLATFORM_NAME(Key, S);
        BYTEE_PLATFORM_NAME(Key, T);
        BYTEE_PLATFORM_NAME(Key, U);
        BYTEE_PLATFORM_NAME(Key, V);
        BYTEE_PLATFORM_NAME(Key, W);
        BYTEE_PLATFORM_NAME(Key, X);
        BYTEE_PLATFORM_NAME(Key, Y);
        BYTEE_PLATFORM_NAME(Key, Z);
        BYTEE_PLATFORM_NAME(Key, Digit0);
        BYTEE_PLATFORM_NAME(Key, Digit1);
        BYTEE_PLATFORM_NAME(Key, Digit2);
        BYTEE_PLATFORM_NAME(Key, Digit3);
        BYTEE_PLATFORM_NAME(Key, Digit4);
        BYTEE_PLATFORM_NAME(Key, Digit5);
        BYTEE_PLATFORM_NAME(Key, Digit6);
        BYTEE_PLATFORM_NAME(Key, Digit7);
        BYTEE_PLATFORM_NAME(Key, Digit8);
        BYTEE_PLATFORM_NAME(Key, Digit9);
        BYTEE_PLATFORM_NAME(Key, GraveAccent);
        BYTEE_PLATFORM_NAME(Key, Minus);
        BYTEE_PLATFORM_NAME(Key, Equal);
        BYTEE_PLATFORM_NAME(Key, LeftBracket);
        BYTEE_PLATFORM_NAME(Key, RightBracket);
        BYTEE_PLATFORM_NAME(Key, Backslash);
        BYTEE_PLATFORM_NAME(Key, Semicolon);
        BYTEE_PLATFORM_NAME(Key, Apostrophe);
        BYTEE_PLATFORM_NAME(Key, Comma);
        BYTEE_PLATFORM_NAME(Key, Period);
        BYTEE_PLATFORM_NAME(Key, Slash);
        BYTEE_PLATFORM_NAME(Key, IntlBackslash);
        BYTEE_PLATFORM_NAME(Key, Escape);
        BYTEE_PLATFORM_NAME(Key, Enter);
        BYTEE_PLATFORM_NAME(Key, Tab);
        BYTEE_PLATFORM_NAME(Key, Backspace);
        BYTEE_PLATFORM_NAME(Key, Space);
        BYTEE_PLATFORM_NAME(Key, Insert);
        BYTEE_PLATFORM_NAME(Key, Delete);
        BYTEE_PLATFORM_NAME(Key, Home);
        BYTEE_PLATFORM_NAME(Key, End);
        BYTEE_PLATFORM_NAME(Key, PageUp);
        BYTEE_PLATFORM_NAME(Key, PageDown);
        BYTEE_PLATFORM_NAME(Key, Left);
        BYTEE_PLATFORM_NAME(Key, Right);
        BYTEE_PLATFORM_NAME(Key, Up);
        BYTEE_PLATFORM_NAME(Key, Down);
        BYTEE_PLATFORM_NAME(Key, CapsLock);
        BYTEE_PLATFORM_NAME(Key, ScrollLock);
        BYTEE_PLATFORM_NAME(Key, NumLock);
        BYTEE_PLATFORM_NAME(Key, PrintScreen);
        BYTEE_PLATFORM_NAME(Key, Pause);
        BYTEE_PLATFORM_NAME(Key, Menu);
        BYTEE_PLATFORM_NAME(Key, F1);
        BYTEE_PLATFORM_NAME(Key, F2);
        BYTEE_PLATFORM_NAME(Key, F3);
        BYTEE_PLATFORM_NAME(Key, F4);
        BYTEE_PLATFORM_NAME(Key, F5);
        BYTEE_PLATFORM_NAME(Key, F6);
        BYTEE_PLATFORM_NAME(Key, F7);
        BYTEE_PLATFORM_NAME(Key, F8);
        BYTEE_PLATFORM_NAME(Key, F9);
        BYTEE_PLATFORM_NAME(Key, F10);
        BYTEE_PLATFORM_NAME(Key, F11);
        BYTEE_PLATFORM_NAME(Key, F12);
        BYTEE_PLATFORM_NAME(Key, F13);
        BYTEE_PLATFORM_NAME(Key, F14);
        BYTEE_PLATFORM_NAME(Key, F15);
        BYTEE_PLATFORM_NAME(Key, F16);
        BYTEE_PLATFORM_NAME(Key, F17);
        BYTEE_PLATFORM_NAME(Key, F18);
        BYTEE_PLATFORM_NAME(Key, F19);
        BYTEE_PLATFORM_NAME(Key, F20);
        BYTEE_PLATFORM_NAME(Key, F21);
        BYTEE_PLATFORM_NAME(Key, F22);
        BYTEE_PLATFORM_NAME(Key, F23);
        BYTEE_PLATFORM_NAME(Key, F24);
        BYTEE_PLATFORM_NAME(Key, Keypad0);
        BYTEE_PLATFORM_NAME(Key, Keypad1);
        BYTEE_PLATFORM_NAME(Key, Keypad2);
        BYTEE_PLATFORM_NAME(Key, Keypad3);
        BYTEE_PLATFORM_NAME(Key, Keypad4);
        BYTEE_PLATFORM_NAME(Key, Keypad5);
        BYTEE_PLATFORM_NAME(Key, Keypad6);
        BYTEE_PLATFORM_NAME(Key, Keypad7);
        BYTEE_PLATFORM_NAME(Key, Keypad8);
        BYTEE_PLATFORM_NAME(Key, Keypad9);
        BYTEE_PLATFORM_NAME(Key, KeypadDecimal);
        BYTEE_PLATFORM_NAME(Key, KeypadDivide);
        BYTEE_PLATFORM_NAME(Key, KeypadMultiply);
        BYTEE_PLATFORM_NAME(Key, KeypadSubtract);
        BYTEE_PLATFORM_NAME(Key, KeypadAdd);
        BYTEE_PLATFORM_NAME(Key, KeypadEnter);
        BYTEE_PLATFORM_NAME(Key, KeypadEqual);
        BYTEE_PLATFORM_NAME(Key, LeftShift);
        BYTEE_PLATFORM_NAME(Key, LeftControl);
        BYTEE_PLATFORM_NAME(Key, LeftAlt);
        BYTEE_PLATFORM_NAME(Key, LeftSuper);
        BYTEE_PLATFORM_NAME(Key, RightShift);
        BYTEE_PLATFORM_NAME(Key, RightControl);
        BYTEE_PLATFORM_NAME(Key, RightAlt);
        BYTEE_PLATFORM_NAME(Key, RightSuper);
    }
    return "unknown key";
}

std::string_view to_string(MouseButton button) noexcept {
    switch (button) {
        BYTEE_PLATFORM_NAME(MouseButton, Left);
        BYTEE_PLATFORM_NAME(MouseButton, Right);
        BYTEE_PLATFORM_NAME(MouseButton, Middle);
        BYTEE_PLATFORM_NAME(MouseButton, Back);
        BYTEE_PLATFORM_NAME(MouseButton, Forward);
    }
    return "unknown mouse button";
}

std::string_view to_string(GamepadButton button) noexcept {
    switch (button) {
        BYTEE_PLATFORM_NAME(GamepadButton, South);
        BYTEE_PLATFORM_NAME(GamepadButton, East);
        BYTEE_PLATFORM_NAME(GamepadButton, West);
        BYTEE_PLATFORM_NAME(GamepadButton, North);
        BYTEE_PLATFORM_NAME(GamepadButton, LeftShoulder);
        BYTEE_PLATFORM_NAME(GamepadButton, RightShoulder);
        BYTEE_PLATFORM_NAME(GamepadButton, Back);
        BYTEE_PLATFORM_NAME(GamepadButton, Start);
        BYTEE_PLATFORM_NAME(GamepadButton, Guide);
        BYTEE_PLATFORM_NAME(GamepadButton, LeftStick);
        BYTEE_PLATFORM_NAME(GamepadButton, RightStick);
        BYTEE_PLATFORM_NAME(GamepadButton, DpadUp);
        BYTEE_PLATFORM_NAME(GamepadButton, DpadRight);
        BYTEE_PLATFORM_NAME(GamepadButton, DpadDown);
        BYTEE_PLATFORM_NAME(GamepadButton, DpadLeft);
    }
    return "unknown gamepad button";
}

std::string_view to_string(GamepadStick stick) noexcept {
    switch (stick) {
        BYTEE_PLATFORM_NAME(GamepadStick, Left);
        BYTEE_PLATFORM_NAME(GamepadStick, Right);
    }
    return "unknown stick";
}

std::string_view to_string(GamepadTrigger trigger) noexcept {
    switch (trigger) {
        BYTEE_PLATFORM_NAME(GamepadTrigger, Left);
        BYTEE_PLATFORM_NAME(GamepadTrigger, Right);
    }
    return "unknown trigger";
}

#undef BYTEE_PLATFORM_NAME

} // namespace bytee::platform
