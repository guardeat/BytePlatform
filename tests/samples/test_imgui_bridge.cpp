// samples/imgui: Dear ImGui gets everything it needs from our events. On scripted windows, without a renderer.

#include "imgui_bridge.hpp"
#include "imgui_keys.hpp"

#include <bytee/platform/bytee_platform.hpp>
#include <bytee/platform/scripted.hpp>

#include <doctest/doctest.h>

#include <array>
#include <cstddef>
#include <imgui.h>
#include <initializer_list>
#include <set>
#include <string_view>
#include <utility>

namespace platform = bytee::platform;
namespace scripted = bytee::platform::scripted;
using bytee::samples::ImGuiBridge;
using platform::Key;
using platform::MouseButton;

namespace {

platform::Window open(platform::Platform& platform) {
    platform::Result<platform::Window> opened = platform.create_window({.size = {.width = 800, .height = 600}});
    REQUIRE(opened.has_value());
    return *std::move(opened);
}

platform::Platform scripted_platform() {
    platform::Result<platform::Platform> created = platform::Platform::create();
    REQUIRE(created.has_value());
    return *std::move(created);
}

// One ImGui window at a fixed place with a text field and a button.
struct Scene {
    platform::Platform platform = scripted_platform();
    platform::Window window = open(platform);
    ImGuiBridge ui;
    std::array<char, 32> text{};
    int clicks = 0;
    ImVec2 wheel; // this frame's: ImGui forgets it when the frame ends
    ImVec2 field; // centers
    ImVec2 button;

    Scene() {
        static_cast<void>(ImGui::GetIO().Fonts->Build()); // a renderer would do it
        frame();
        frame();
    }

    void frame(std::initializer_list<platform::Event> events = {}) {
        for (const platform::Event& event : events) {
            scripted::push_event(platform, event);
        }
        platform.poll();
        ui.begin_frame(platform, window, 1.0f / 60.0f);
        wheel = {ImGui::GetIO().MouseWheelH, ImGui::GetIO().MouseWheel};
        ImGui::SetNextWindowPos({10.0f, 10.0f});
        ImGui::SetNextWindowSize({300.0f, 200.0f});
        ImGui::Begin("Test");
        ImGui::InputText("Text", text.data(), text.size());
        field = center();
        if (ImGui::Button("Button")) {
            ++clicks;
        }
        button = center();
        ImGui::End();
        ImGui::Render();
    }
    void move_to(ImVec2 position) {
        frame({platform::MouseMoved{.window = window.id(), .position = {position.x, position.y}}});
        frame(); // ImGui decides what is hovered from the frame before
    }
    void click(ImVec2 position) {
        move_to(position);
        frame({platform::MouseButtonPressed{.window = window.id(), .button = MouseButton::Left}});
        frame({platform::MouseButtonReleased{.window = window.id(), .button = MouseButton::Left}});
    }

private:
    static ImVec2 center() {
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        return {min.x + (max.x - min.x) * 0.25f, (min.y + max.y) * 0.5f}; // left of a label
    }
};

} // namespace

TEST_CASE("Every key and mouse button is another one of ImGui's") {
    std::set<ImGuiKey> keys;
    for (std::size_t i = 0; i < platform::k_key_count; ++i) {
        keys.insert(bytee::samples::to_imgui(static_cast<Key>(i)));
    }
    CHECK(keys.size() == platform::k_key_count);
    CHECK_FALSE(keys.contains(ImGuiKey_None));
    CHECK(bytee::samples::to_imgui(Key::KeypadEnter) == ImGuiKey_KeypadEnter);
    CHECK(bytee::samples::to_imgui(MouseButton::Middle) == ImGuiMouseButton_Middle);
}

TEST_CASE("Buttons can be clicked, and the game does not get that click") {
    Scene scene;
    const platform::Event press =
        platform::MouseButtonPressed{.window = scene.window.id(), .button = MouseButton::Left};
    scene.move_to({700.0f, 500.0f});
    CHECK_FALSE(scene.ui.consumes(press));
    scene.click(scene.button);
    CHECK(scene.clicks == 1);
    CHECK(scene.ui.consumes(press));
    CHECK_FALSE(
        scene.ui.consumes(platform::MouseButtonReleased{.window = scene.window.id(), .button = MouseButton::Left}));
}

TEST_CASE("Text goes into a field, beyond ASCII too, and shortcuts work") {
    Scene scene;
    const platform::WindowId id = scene.window.id();
    CHECK_FALSE(scene.ui.consumes(platform::KeyPressed{.window = id, .key = Key::W}));
    scene.click(scene.field);
    CHECK(scene.ui.consumes(platform::KeyPressed{.window = id, .key = Key::W}));
    CHECK_FALSE(scene.ui.consumes(platform::KeyReleased{.window = id, .key = Key::W}));

    scene.frame({platform::TextEntered{.window = id, .character = U'a'},
                 platform::TextEntered{.window = id, .character = U'\u011F'}}); // ğ
    scene.frame();
    CHECK(std::string_view{scene.text.data()} == "a\u011F");

    scene.frame({platform::KeyPressed{.window = id, .key = Key::Backspace}});
    scene.frame({platform::KeyReleased{.window = id, .key = Key::Backspace}});
    CHECK(std::string_view{scene.text.data()} == "a");

    const Key command = ImGui::GetIO().ConfigMacOSXBehaviors ? Key::LeftSuper : Key::RightControl;
    scene.frame(
        {platform::KeyPressed{.window = id, .key = command}, platform::KeyPressed{.window = id, .key = Key::A}});
    scene.frame(); // all of it selected
    scene.frame(
        {platform::KeyReleased{.window = id, .key = Key::A}, platform::KeyReleased{.window = id, .key = command}});
    scene.frame({platform::KeyPressed{.window = id, .key = Key::Delete}});
    scene.frame();
    CHECK(std::string_view{scene.text.data()}.empty());
}

TEST_CASE("Scrolling, the display's sizes and losing the focus arrive") {
    Scene scene;
    const platform::WindowId id = scene.window.id();
    scripted::set_content_scale(scene.window, 2.0f);
    scene.frame({platform::MouseScrolled{.window = id, .scroll = {1.0f, 2.0f}},
                 platform::KeyPressed{.window = id, .key = Key::W}});
    const ImGuiIO& io = ImGui::GetIO();
    CHECK(io.DisplaySize.x == 800.0f);
    CHECK(io.DisplayFramebufferScale.y == 2.0f);
    CHECK(scene.wheel.y == 2.0f);
    CHECK(scene.wheel.x == -1.0f);
    scene.frame();
    CHECK(ImGui::IsKeyDown(ImGuiKey_W));

    scripted::set_focused(scene.window, false);
    scene.frame();
    scene.frame();
    CHECK_FALSE(ImGui::IsKeyDown(ImGuiKey_W));
    CHECK_FALSE(ImGui::IsMousePosValid());
}

TEST_CASE("Another window's events are not for this UI") {
    Scene scene;
    const platform::Window other = open(scene.platform);
    scene.frame({platform::KeyPressed{.window = other.id(), .key = Key::W}});
    scene.frame();
    CHECK_FALSE(ImGui::IsKeyDown(ImGuiKey_W));
}

TEST_CASE("A captured cursor is not over the UI, whatever its position") {
    Scene scene;
    const platform::Event press =
        platform::MouseButtonPressed{.window = scene.window.id(), .button = MouseButton::Left};
    scene.move_to(scene.button);
    CHECK(scene.ui.consumes(press));
    scene.window.set_cursor_captured(true);
    scene.click(scene.button);
    CHECK(scene.clicks == 0);
    CHECK_FALSE(scene.ui.consumes(press));
    scene.window.set_cursor_captured(false);
    scene.click(scene.button);
    CHECK(scene.clicks == 1);
}

TEST_CASE("The cursor's shape follows the UI, and leaving the window leaves its widgets") {
    Scene scene;
    scene.move_to(scene.field);
    scene.frame();
    CHECK(scene.window.cursor_shape() == platform::CursorShape::Text);
    scene.frame({platform::MouseLeft{scene.window.id()}});
    scene.frame();
    CHECK_FALSE(ImGui::IsMousePosValid());
    CHECK(scene.window.cursor_shape() == platform::CursorShape::Arrow);
}

TEST_CASE("ImGui uses the platform's clipboard") {
    Scene scene;
    scene.platform.set_clipboard_text("from elsewhere");
    CHECK(std::string_view{ImGui::GetClipboardText()} == "from elsewhere");
    ImGui::SetClipboardText("from the UI");
    CHECK(scene.platform.clipboard_text() == "from the UI");
}
