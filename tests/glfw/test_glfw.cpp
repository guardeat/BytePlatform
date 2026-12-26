// bytee::platform_glfw: one platform at a time, and what GLFW reports about windows. Headless: GLFW's null platform
// does what the test asks of its windows (through the private WindowImpl) and calls the callbacks of real ones.

#include "scene.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <string_view>
#include <utility>
#include <vector>

namespace platform = bytee::platform;
using bytee::tests::contains;
using bytee::tests::headless_platform;
using bytee::tests::Scene;
using platform::Event;
using platform::Size;

TEST_CASE("Only one platform is alive at a time; another one may follow it") {
    {
        const platform::Platform first = headless_platform();
        const platform::Result<platform::Platform> second = platform::Platform::create({.headless = true});
        REQUIRE_FALSE(second.has_value());
        CHECK(second.error().code == platform::ErrorCode::AlreadyExists);
    }
    const platform::Platform next = headless_platform();
    CHECK(next.events().empty());
}

TEST_CASE("Creating a platform leaves the working directory alone") {
    const std::filesystem::path before = std::filesystem::current_path();
    const platform::Platform platform = headless_platform();
    CHECK(std::filesystem::current_path() == before);
}

TEST_CASE("Resizing is one event with both sizes") {
    Scene scene;
    const Size size{.width = 800, .height = 500};
    glfwSetWindowSize(scene.glfw(), 800, 500);
    const std::vector<Event> events = scene.next_events();
    CHECK(scene.window.size() == size);
    CHECK(events == std::vector<Event>{platform::WindowResized{
                        .window = scene.window.id(), .size = size, .framebuffer = scene.window.framebuffer_size()}});
}

TEST_CASE("Minimizing and restoring are reported") {
    Scene scene;
    glfwIconifyWindow(scene.glfw());
    CHECK(contains(scene.next_events(), Event{platform::WindowMinimized{scene.window.id()}}));
    CHECK(scene.window.is_minimized());
    glfwRestoreWindow(scene.glfw());
    CHECK(contains(scene.next_events(), Event{platform::WindowRestored{scene.window.id()}}));
    CHECK_FALSE(scene.window.is_minimized());
}

TEST_CASE("The focus moves from window to window") {
    Scene scene;
    CHECK(scene.window.is_focused());
    const platform::Window second = Scene::open(scene.platform);
    CHECK(second.is_focused());
    CHECK_FALSE(scene.window.is_focused());
    CHECK(scene.next_events() ==
          std::vector<Event>{platform::WindowUnfocused{scene.window.id()}, platform::WindowFocused{second.id()}});
}

TEST_CASE("Descriptions reach GLFW") {
    platform::Platform platform = headless_platform();
    platform::Result<platform::Window> window =
        platform.create_window({.title = "Başlık", .resizable = false, .visible = false});
    REQUIRE(window.has_value());
    GLFWwindow* handle = platform::detail::ImplAccess::get(*window).handle.get();
    CHECK(glfwGetWindowAttrib(handle, GLFW_RESIZABLE) == GLFW_FALSE);
    CHECK(glfwGetWindowAttrib(handle, GLFW_VISIBLE) == GLFW_FALSE);
    CHECK_FALSE(window->is_focused());
    window->set_visible(true);
    CHECK(glfwGetWindowAttrib(handle, GLFW_VISIBLE) == GLFW_TRUE);
    CHECK(std::string_view{glfwGetWindowTitle(handle)} == "Başlık");
    window->set_title("Yeni");
    CHECK(std::string_view{glfwGetWindowTitle(handle)} == "Yeni");
}

TEST_CASE("Capturing the cursor sets GLFW's cursor mode") {
    Scene scene;
    scene.window.set_cursor_captured(true);
    CHECK(glfwGetInputMode(scene.glfw(), GLFW_CURSOR) == GLFW_CURSOR_DISABLED);
    scene.window.set_cursor_captured(false);
    CHECK(glfwGetInputMode(scene.glfw(), GLFW_CURSOR) == GLFW_CURSOR_NORMAL);
}

TEST_CASE("Leaving fullscreen puts the window back as it was") {
    Scene scene;
    const auto position = [&scene] {
        std::pair<int, int> result;
        glfwGetWindowPos(scene.glfw(), &result.first, &result.second);
        return result;
    };
    glfwSetWindowPos(scene.glfw(), 120, 90);
    REQUIRE(scene.window.enter_fullscreen().has_value());
    CHECK(position() == std::pair{0, 0});
    scene.window.leave_fullscreen();
    CHECK(position() == std::pair{120, 90});
    CHECK(glfwGetWindowMonitor(scene.glfw()) == nullptr);
    CHECK(glfwGetWindowAttrib(scene.glfw(), GLFW_DECORATED) == GLFW_TRUE);
    CHECK(glfwGetWindowAttrib(scene.glfw(), GLFW_RESIZABLE) == GLFW_TRUE);
}
