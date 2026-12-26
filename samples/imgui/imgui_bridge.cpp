#include "imgui_bridge.hpp"

#include "imgui_keys.hpp"

#include <algorithm>
#include <cfloat>
#include <cstdint>
#include <imgui.h>
#include <optional>
#include <variant>

namespace bytee::samples {

namespace {

using platform::Key;

ImVec2 to_vec(platform::Size size) noexcept {
    return {static_cast<float>(size.width), static_cast<float>(size.height)};
}

void feed_key(std::optional<Key> key, bool down) {
    if (key) {
        ImGui::GetIO().AddKeyEvent(to_imgui(*key), down);
    }
}

// Everything but the modifier keys, which ImGui wants on their own.
struct Feed {
    void operator()(const platform::KeyPressed& event) const { feed_key(event.key, true); }
    void operator()(const platform::KeyReleased& event) const { feed_key(event.key, false); }
    void operator()(const platform::TextEntered& event) const {
        ImGui::GetIO().AddInputCharacter(static_cast<std::uint32_t>(event.character));
    }
    void operator()(const platform::MouseMoved& event) const {
        ImGui::GetIO().AddMousePosEvent(event.position.x, event.position.y);
    }
    void operator()(const platform::MouseButtonPressed& event) const {
        ImGui::GetIO().AddMouseButtonEvent(to_imgui(event.button), true);
    }
    void operator()(const platform::MouseButtonReleased& event) const {
        ImGui::GetIO().AddMouseButtonEvent(to_imgui(event.button), false);
    }
    void operator()(const platform::MouseScrolled& event) const {
        ImGui::GetIO().AddMouseWheelEvent(0.0f - event.scroll.x, event.scroll.y); // ImGui: positive to the left
    }
    void operator()(const platform::WindowFocused&) const { ImGui::GetIO().AddFocusEvent(true); }
    void operator()(const platform::WindowUnfocused&) const {
        ImGui::GetIO().AddFocusEvent(false);
        ImGui::GetIO().AddMousePosEvent(-FLT_MAX, -FLT_MAX); // nowhere: nothing stays hovered
    }
    void operator()(const platform::EventsLost&) const {
        ImGui::GetIO().ClearInputKeys();
        ImGui::GetIO().ClearInputMouse();
    }
    void operator()(const auto&) const {} // the window's size is read from the window; gamepads are for the game
};

// Whether `event` belongs to another window.
bool is_elsewhere(const platform::Event& event, platform::WindowId window) noexcept {
    return std::visit(
        [window](const auto& kind) {
            if constexpr (requires { kind.window; }) {
                return kind.window != window;
            } else {
                return false;
            }
        },
        event);
}

// Whether `event` is about where a captured cursor is: nowhere, so not over a widget.
bool is_pointing(const platform::Event& event) noexcept {
    return std::holds_alternative<platform::MouseMoved>(event) ||
           std::holds_alternative<platform::MouseButtonPressed>(event) ||
           std::holds_alternative<platform::MouseScrolled>(event);
}

} // namespace

ImGuiBridge::ImGuiBridge() {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr; // no imgui.ini next to the program
    io.BackendPlatformName = "bytee::platform";
}

ImGuiBridge::~ImGuiBridge() {
    ImGui::DestroyContext();
}

void ImGuiBridge::begin_frame(const platform::Window& window, std::span<const platform::Event> events, float seconds) {
    ImGuiIO& io = ImGui::GetIO();
    const platform::Size size = window.size();
    const platform::Size framebuffer = window.framebuffer_size();
    io.DisplaySize = to_vec(size);
    if (size.width > 0 && size.height > 0) {
        io.DisplayFramebufferScale = {static_cast<float>(framebuffer.width) / static_cast<float>(size.width),
                                      static_cast<float>(framebuffer.height) / static_cast<float>(size.height)};
    }
    io.DeltaTime = std::max(seconds, 1e-6f); // ImGui wants it positive

    input_.begin_frame();
    for (const platform::Event& event : events) {
        if (!is_elsewhere(event, window.id()) && !(window.is_cursor_captured() && is_pointing(event))) {
            feed(event);
        }
    }
    if (window.is_cursor_captured()) {
        io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
    }
    ImGui::NewFrame();
}

bool ImGuiBridge::consumes(const platform::Event& event) const {
    const ImGuiIO& io = ImGui::GetIO();
    if (std::holds_alternative<platform::KeyPressed>(event) || std::holds_alternative<platform::TextEntered>(event)) {
        return io.WantCaptureKeyboard;
    }
    if (std::holds_alternative<platform::MouseButtonPressed>(event) ||
        std::holds_alternative<platform::MouseScrolled>(event)) {
        return io.WantCaptureMouse;
    }
    return false;
}

void ImGuiBridge::feed(const platform::Event& event) {
    input_.apply(event);
    if (std::holds_alternative<platform::KeyPressed>(event) || std::holds_alternative<platform::KeyReleased>(event)) {
        const auto held = [this](Key left, Key right) {
            return input_.keyboard.down(left) || input_.keyboard.down(right);
        };
        ImGuiIO& io = ImGui::GetIO(); // first the modifiers, so that Ctrl is down when the C of Ctrl+C arrives
        io.AddKeyEvent(ImGuiMod_Ctrl, held(Key::LeftControl, Key::RightControl));
        io.AddKeyEvent(ImGuiMod_Shift, held(Key::LeftShift, Key::RightShift));
        io.AddKeyEvent(ImGuiMod_Alt, held(Key::LeftAlt, Key::RightAlt));
        io.AddKeyEvent(ImGuiMod_Super, held(Key::LeftSuper, Key::RightSuper));
    }
    std::visit(Feed{}, event);
}

} // namespace bytee::samples
