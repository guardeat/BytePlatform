// Prints what a platform reports: keys, text, the mouse, gamepads, and what happens to the window. The mouse's position
// is in the title, not among the lines. A click captures the cursor, Escape frees it, and Escape again ends the
// program.
// Alt+Enter goes to fullscreen and back.
//
//   01_input_viewer [--headless] [--frames N]

#include "event_text.hpp"

#include <bytee/platform/bytee_platform.hpp>

#include <charconv>
#include <cstdint>
#include <cstdio>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace platform = bytee::platform;

namespace {

struct Options {
    bool headless = false;
    std::optional<std::uint32_t> frames; // none: until the window is closed
};

std::optional<Options> parse(std::span<char* const> arguments) {
    Options options;
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        const std::string_view argument = arguments[i];
        if (argument == "--headless") {
            options.headless = true;
        } else if (argument == "--frames" && i + 1 < arguments.size()) {
            const std::string_view text = arguments[++i];
            std::uint32_t frames = 0;
            if (std::from_chars(text.data(), text.data() + text.size(), frames).ec != std::errc{}) {
                return std::nullopt;
            }
            options.frames = frames;
        } else {
            return std::nullopt;
        }
    }
    return options;
}

int fail(const platform::Error& error) {
    std::fprintf(stderr, "%s\n", error.message.c_str());
    return 1;
}

void print(std::span<const platform::Event> events) {
    for (const platform::Event& event : events) {
        if (!std::holds_alternative<platform::MouseMoved>(event)) {
            std::puts(bytee::samples::to_text(event).c_str());
        }
    }
}

void show_mouse(platform::Window& window, const platform::Mouse& mouse) {
    if (mouse.motion() != bytee::math::Vec2{}) {
        window.set_title(std::format("Input viewer - mouse at {:.0f}, {:.0f}{}", mouse.position().x, mouse.position().y,
                                     window.is_cursor_captured() ? " (captured, Escape frees it)" : ""));
    }
}

void print(const platform::Monitor& monitor) {
    std::puts(std::format("monitor: {}, {} x {} points, scale {}, {} Hz", monitor.name, monitor.size.width,
                          monitor.size.height, monitor.scale,
                          monitor.refresh_rate ? std::to_string(*monitor.refresh_rate) : "unknown")
                  .c_str());
}

void toggle_fullscreen(platform::Window& window) {
    if (window.is_fullscreen()) {
        window.leave_fullscreen();
    } else if (const platform::Result<void> entered = window.enter_fullscreen(); !entered) {
        std::fprintf(stderr, "%s\n", entered.error().message.c_str());
    }
}

void control(platform::Window& window, const platform::Input& input) {
    const bool alt = input.keyboard.down(platform::Key::LeftAlt) || input.keyboard.down(platform::Key::RightAlt);
    if (alt && input.keyboard.pressed(platform::Key::Enter)) {
        toggle_fullscreen(window);
    }
    if (input.mouse.pressed(platform::MouseButton::Left)) {
        window.set_cursor_captured(true);
    }
    if (input.keyboard.pressed(platform::Key::Escape)) {
        if (window.is_cursor_captured()) {
            window.set_cursor_captured(false);
        } else {
            window.request_close();
        }
    }
}

} // namespace

int main(int argc, char** argv) {
    const std::optional<Options> options = parse(std::span{argv, static_cast<std::size_t>(argc)}.subspan(1));
    if (!options) {
        std::fputs("usage: 01_input_viewer [--headless] [--frames N]\n", stderr);
        return 2;
    }
    platform::Result<platform::Platform> platform = platform::Platform::create({.headless = options->headless});
    if (!platform) {
        return fail(platform.error());
    }
    platform::Result<platform::Window> window =
        platform->create_window({.title = "Input viewer", .size = {.width = 640, .height = 400}});
    if (!window) {
        return fail(window.error());
    }

    for (const platform::Monitor& monitor : platform->monitors()) {
        print(monitor);
    }
    platform::Input input;
    for (std::uint32_t frame = 0; !window->should_close() && frame != options->frames; ++frame) {
        platform->wait_for(0.02f); // nothing to draw: sleep until something happens; gamepads do not wake us up
        print(platform->events());
        input.update(platform->events());
        show_mouse(*window, input.mouse);
        control(*window, input);
    }
    return 0;
}
