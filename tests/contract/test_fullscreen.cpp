// Monitors and fullscreen windows with any implementation.

#include <bytee/platform/bytee_platform.hpp>

#include <doctest/doctest.h>

#include <algorithm>
#include <utility>
#include <vector>

namespace platform = bytee::platform;
using platform::Size;

namespace {

constexpr Size k_size{.width = 640, .height = 480};

struct Scene {
    platform::Platform platform = headless_platform();
    platform::Window window;

    explicit Scene(bool visible = true)
        : window(open(platform, visible)) {
        platform.poll();
    }

private:
    static platform::Platform headless_platform() {
        platform::Result<platform::Platform> created = platform::Platform::create({.headless = true});
        REQUIRE(created.has_value());
        return *std::move(created);
    }
    static platform::Window open(platform::Platform& platform, bool visible) {
        platform::Result<platform::Window> opened = platform.create_window({.size = k_size, .visible = visible});
        REQUIRE(opened.has_value());
        return *std::move(opened);
    }
};

} // namespace

TEST_CASE("Monitors are listed with their size, and keep their ids") {
    const Scene scene;
    const std::vector<platform::Monitor> monitors = scene.platform.monitors();
    REQUIRE_FALSE(monitors.empty());
    for (const platform::Monitor& monitor : monitors) {
        CHECK(monitor.id.is_valid());
        CHECK_FALSE(monitor.name.empty());
        CHECK(monitor.size.width > 0);
        CHECK(monitor.size.height > 0);
        CHECK(monitor.scale > 0.0f);
    }
    CHECK(scene.platform.monitors() == monitors);
}

TEST_CASE("A fullscreen window covers its monitor, and gets its size back") {
    Scene scene;
    const platform::Monitor monitor = scene.platform.monitors().front();
    CHECK_FALSE(scene.window.is_fullscreen());

    REQUIRE(scene.window.enter_fullscreen(monitor.id).has_value());
    CHECK(scene.window.is_fullscreen());
    CHECK(scene.window.size() == monitor.size);
    scene.platform.poll();
    CHECK(std::ranges::count(scene.platform.events(), platform::Event{platform::WindowResized{
                                                          .window = scene.window.id(),
                                                          .size = monitor.size,
                                                          .framebuffer = scene.window.framebuffer_size()}}) == 1);

    REQUIRE(scene.window.enter_fullscreen().has_value()); // it is already there
    CHECK(scene.window.size() == monitor.size);

    scene.window.leave_fullscreen();
    CHECK_FALSE(scene.window.is_fullscreen());
    CHECK(scene.window.size() == k_size);
    scene.window.leave_fullscreen(); // nothing to leave
    CHECK(scene.window.size() == k_size);
}

TEST_CASE("Without a monitor named, the window covers one that is there") {
    Scene scene;
    REQUIRE(scene.window.enter_fullscreen().has_value());
    CHECK(scene.window.size() == scene.platform.monitors().front().size);
}

TEST_CASE("A monitor that is not connected cannot be covered") {
    Scene scene;
    for (const platform::MonitorId id : {platform::MonitorId{}, platform::MonitorId{1000}}) {
        const platform::Result<void> entered = scene.window.enter_fullscreen(id);
        REQUIRE_FALSE(entered.has_value());
        CHECK(entered.error().code == platform::ErrorCode::Unavailable);
        CHECK_FALSE(scene.window.is_fullscreen());
        CHECK(scene.window.size() == k_size);
    }
}

TEST_CASE("Going fullscreen shows a hidden window; hiding it ends fullscreen") {
    Scene scene{false};
    CHECK_FALSE(scene.window.is_focused());
    REQUIRE(scene.window.enter_fullscreen().has_value());
    CHECK(scene.window.is_focused());
    scene.window.set_visible(false);
    CHECK_FALSE(scene.window.is_fullscreen());
    CHECK_FALSE(scene.window.is_focused());
    CHECK(scene.window.size() == k_size);
}
