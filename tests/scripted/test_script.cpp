// scripted.hpp: scripted events and windows.

#include <bytee/platform/bytee_platform.hpp>
#include <bytee/platform/scripted.hpp>

#include <doctest/doctest.h>

#include <array>
#include <cstdint>
#include <initializer_list>
#include <ranges>
#include <string_view>
#include <vector>

namespace platform = bytee::platform;
namespace scripted = bytee::platform::scripted;
using platform::Event;
using platform::Key;
using platform::Size;

namespace {

struct Scene {
    platform::Platform platform;
    platform::Window window;
};

Scene make_scene(const platform::PlatformDesc& desc = {}) {
    platform::Result<platform::Platform> created = platform::Platform::create(desc);
    REQUIRE(created.has_value());
    platform::Result<platform::Window> window =
        created->create_window({.title = "Scripted", .size = {.width = 800, .height = 600}});
    REQUIRE(window.has_value());
    created->poll(); // opening it gave it the focus
    created->poll();
    return {.platform = *std::move(created), .window = *std::move(window)};
}

// The events of the next poll.
std::vector<Event> next_events(platform::Platform& platform) {
    platform.poll();
    return platform.events() | std::ranges::to<std::vector>();
}

} // namespace

TEST_CASE("Scripted events arrive with the next poll, in order") {
    Scene scene = make_scene();
    const Event press = platform::KeyPressed{.window = scene.window.id(), .key = Key::Escape};
    const Event text = platform::TextEntered{.window = scene.window.id(), .character = U'ş'};
    scripted::push_event(scene.platform, press);
    scripted::push_event(scene.platform, text);
    CHECK(scene.platform.events().empty());
    CHECK(next_events(scene.platform) == std::vector{press, text});
    CHECK(next_events(scene.platform).empty());
}

TEST_CASE("More events than the capacity end in EventsLost, and no key stays down") {
    Scene scene = make_scene({.event_capacity = 2});
    platform::Input input;
    scripted::push_event(scene.platform, platform::KeyPressed{.window = scene.window.id(), .key = Key::W});
    scripted::push_event(scene.platform, platform::KeyPressed{.window = scene.window.id(), .key = Key::A});
    scripted::push_event(scene.platform, platform::KeyReleased{.window = scene.window.id(), .key = Key::W});
    scene.platform.poll();
    REQUIRE(scene.platform.events().size() == 3);
    CHECK(scene.platform.events().back() == Event{platform::EventsLost{.count = 1}});
    input.update(scene.platform.events());
    CHECK_FALSE(input.keyboard.down(Key::W));
    CHECK_FALSE(input.keyboard.down(Key::A));
}

TEST_CASE("The close button asks; the program decides") {
    Scene scene = make_scene();
    scripted::click_close(scene.window);
    CHECK(next_events(scene.platform) == std::vector<Event>{platform::WindowCloseRequested{scene.window.id()}});
    CHECK(scene.window.should_close());
}

TEST_CASE("Resizing and scaling change the window and report it once") {
    Scene scene = make_scene();
    const platform::WindowId id = scene.window.id();
    const Size size{.width = 1000, .height = 500};
    scripted::resize(scene.window, size);
    scripted::resize(scene.window, size); // no change, no event
    CHECK(scene.window.size() == size);
    CHECK(next_events(scene.platform) ==
          std::vector<Event>{platform::WindowResized{.window = id, .size = size, .framebuffer = size}});

    const Size pixels{.width = 2000, .height = 1000};
    scripted::set_content_scale(scene.window, 2.0f);
    CHECK(scene.window.size() == size);
    CHECK(scene.window.framebuffer_size() == pixels);
    CHECK(scene.window.content_scale() == 2.0f);
    CHECK(next_events(scene.platform) ==
          std::vector<Event>{platform::WindowScaleChanged{.window = id, .scale = 2.0f},
                             platform::WindowResized{.window = id, .size = size, .framebuffer = pixels}});
}

TEST_CASE("Minimizing takes the framebuffer and the focus; restoring gives them back") {
    Scene scene = make_scene();
    const platform::WindowId id = scene.window.id();
    const Size size = scene.window.size();
    scripted::set_minimized(scene.window, true);
    CHECK(scene.window.is_minimized());
    CHECK(scene.window.framebuffer_size() == Size{});
    CHECK_FALSE(scene.window.is_focused());
    CHECK(next_events(scene.platform) == std::vector<Event>{platform::WindowMinimized{id},
                                                            platform::WindowResized{.window = id, .size = size},
                                                            platform::WindowUnfocused{id}});

    scripted::set_minimized(scene.window, false);
    CHECK_FALSE(scene.window.is_minimized());
    CHECK(scene.window.framebuffer_size() == size);
    CHECK(scene.window.is_focused());
}

TEST_CASE("One window at a time has the focus") {
    Scene scene = make_scene();
    CHECK(scene.window.is_focused());
    platform::Result<platform::Window> second = scene.platform.create_window();
    REQUIRE(second.has_value());
    CHECK(second->is_focused());
    CHECK_FALSE(scene.window.is_focused());
    CHECK(next_events(scene.platform) ==
          std::vector<Event>{platform::WindowUnfocused{scene.window.id()}, platform::WindowFocused{second->id()}});

    scripted::set_focused(scene.window, false); // it does not have it
    CHECK(second->is_focused());
    scripted::set_focused(*second, false); // to another program
    CHECK_FALSE(second->is_focused());
}

TEST_CASE("The script sees what the program did") {
    Scene scene = make_scene();
    CHECK(scripted::title(scene.window) == "Scripted");
    scene.window.set_title("Level 2");
    CHECK(scripted::title(scene.window) == "Level 2");
    CHECK(scripted::is_visible(scene.window));
    scene.window.set_visible(false);
    CHECK_FALSE(scripted::is_visible(scene.window));
    CHECK_FALSE(scene.window.is_focused());
    scene.platform.wake();
    CHECK(scripted::wake_count(scene.platform) == 1);
}

TEST_CASE("A window covers another monitor with its scale, and gets its own back") {
    Scene scene = make_scene();
    const Size windowed = scene.window.size();
    const Size size{.width = 1512, .height = 982};
    const platform::MonitorId second = scripted::connect_monitor(scene.platform, size, 2.0f);
    CHECK(scene.platform.monitors().back().id == second);

    REQUIRE(scene.window.enter_fullscreen(second).has_value());
    CHECK(scene.window.size() == size);
    CHECK(scene.window.framebuffer_size() == Size{.width = 3024, .height = 1964});
    CHECK(scene.window.content_scale() == 2.0f);

    REQUIRE(scene.window.enter_fullscreen(scene.platform.monitors().front().id).has_value()); // from one to another
    CHECK(scene.window.content_scale() == 1.0f);

    scene.window.leave_fullscreen();
    CHECK(scene.window.size() == windowed);
    CHECK(scene.window.framebuffer_size() == windowed);
}

TEST_CASE("A window whose monitor is disconnected gets its size back when it leaves fullscreen") {
    Scene scene = make_scene();
    const Size windowed = scene.window.size();
    const platform::MonitorId second = scripted::connect_monitor(scene.platform, {.width = 800, .height = 600});
    REQUIRE(scene.window.enter_fullscreen(second).has_value());
    scripted::disconnect_monitor(scene.platform, second);
    CHECK_FALSE(scene.window.enter_fullscreen(second).has_value());
    CHECK(scene.window.is_fullscreen());
    scene.window.leave_fullscreen();
    CHECK(scene.window.size() == windowed);
}

TEST_CASE("Without any monitor there is no fullscreen") {
    Scene scene = make_scene();
    scripted::disconnect_monitor(scene.platform, scene.platform.monitors().front().id);
    CHECK(scene.platform.monitors().empty());
    const platform::Result<void> entered = scene.window.enter_fullscreen();
    REQUIRE_FALSE(entered.has_value());
    CHECK(entered.error().code == platform::ErrorCode::Unavailable);
}
