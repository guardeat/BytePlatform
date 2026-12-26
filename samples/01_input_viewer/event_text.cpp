#include "event_text.hpp"

#include <cstdint>
#include <format>
#include <optional>
#include <variant>

namespace bytee::samples {

namespace {

std::string key_name(std::optional<platform::Key> key) {
    return std::string{key ? platform::to_string(*key) : "(no name)"};
}

std::string size_text(platform::Size size) {
    return std::format("{} x {}", size.width, size.height);
}

std::string to_utf8(char32_t character) {
    const auto code = static_cast<std::uint32_t>(character);
    const auto tail = [code](unsigned shift) { return static_cast<char>(0x80u | ((code >> shift) & 0x3Fu)); };
    if (code < 0x80u) {
        return {static_cast<char>(code)};
    }
    if (code < 0x800u) {
        return {static_cast<char>(0xC0u | (code >> 6u)), tail(0)};
    }
    if (code < 0x10000u) {
        return {static_cast<char>(0xE0u | (code >> 12u)), tail(6), tail(0)};
    }
    return {static_cast<char>(0xF0u | (code >> 18u)), tail(12), tail(6), tail(0)};
}

struct ToText {
    std::string operator()(const platform::WindowCloseRequested&) const { return "window: close requested"; }
    std::string operator()(const platform::WindowResized& event) const {
        return std::format("window: resized to {} points, {} pixels", size_text(event.size),
                           size_text(event.framebuffer));
    }
    std::string operator()(const platform::WindowScaleChanged& event) const {
        return std::format("window: scale {}", event.scale);
    }
    std::string operator()(const platform::WindowFocused&) const { return "window: focused"; }
    std::string operator()(const platform::WindowUnfocused&) const { return "window: lost the focus"; }
    std::string operator()(const platform::WindowMinimized&) const { return "window: minimized"; }
    std::string operator()(const platform::WindowRestored&) const { return "window: restored"; }

    std::string operator()(const platform::KeyPressed& event) const {
        return std::format("key {}: {} (scancode {})", event.repeat ? "repeated" : "pressed", key_name(event.key),
                           event.scancode);
    }
    std::string operator()(const platform::KeyReleased& event) const {
        return std::format("key released: {} (scancode {})", key_name(event.key), event.scancode);
    }
    std::string operator()(const platform::TextEntered& event) const {
        return std::format("text: {} (U+{:04X})", to_utf8(event.character),
                           static_cast<std::uint32_t>(event.character));
    }

    std::string operator()(const platform::MouseMoved& event) const {
        return std::format("mouse: at {}, {}, moved by {}, {}", event.position.x, event.position.y, event.motion.x,
                           event.motion.y);
    }
    std::string operator()(const platform::MouseButtonPressed& event) const {
        return std::format("mouse pressed: {}", platform::to_string(event.button));
    }
    std::string operator()(const platform::MouseButtonReleased& event) const {
        return std::format("mouse released: {}", platform::to_string(event.button));
    }
    std::string operator()(const platform::MouseScrolled& event) const {
        return std::format("mouse scrolled: {}, {}", event.scroll.x, event.scroll.y);
    }

    std::string operator()(const platform::GamepadConnected&) const { return "gamepad: connected"; }
    std::string operator()(const platform::GamepadDisconnected&) const { return "gamepad: disconnected"; }
    std::string operator()(const platform::GamepadButtonPressed&) const { return "gamepad: button pressed"; }
    std::string operator()(const platform::GamepadButtonReleased&) const { return "gamepad: button released"; }
    std::string operator()(const platform::GamepadStickMoved&) const { return "gamepad: stick moved"; }
    std::string operator()(const platform::GamepadTriggerMoved&) const { return "gamepad: trigger moved"; }

    std::string operator()(const platform::EventsLost& event) const {
        return std::format("{} events lost", event.count);
    }
};

} // namespace

std::string to_text(const platform::Event& event) {
    return std::visit(ToText{}, event);
}

} // namespace bytee::samples
