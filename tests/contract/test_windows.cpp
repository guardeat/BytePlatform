// What windows do with any implementation: opening, ids, closing, capture, moving.

#include <bytee/platform/bytee_platform.hpp>

#include <doctest/doctest.h>

#include <algorithm>
#include <cstddef>
#include <span>
#include <type_traits>
#include <utility>
#include <variant>

namespace platform = bytee::platform;
using platform::Size;

static_assert(!std::is_copy_constructible_v<platform::Window>);
static_assert(std::is_nothrow_move_constructible_v<platform::Window>);

namespace {

platform::Platform headless_platform() {
    platform::Result<platform::Platform> created = platform::Platform::create({.headless = true});
    REQUIRE(created.has_value());
    return *std::move(created);
}

platform::Window open(platform::Platform& platform, const platform::WindowDesc& desc = {}) {
    platform::Result<platform::Window> window = platform.create_window(desc);
    REQUIRE(window.has_value());
    return *std::move(window);
}

std::ptrdiff_t count(std::span<const platform::Event> events, const platform::Event& event) {
    return std::ranges::count(events, event);
}

} // namespace

TEST_CASE("A window opens with the size asked for") {
    platform::Platform platform = headless_platform();
    const platform::Window window = open(platform, {.title = "Test", .size = {.width = 640, .height = 480}});
    CHECK(window.id().is_valid());
    CHECK(window.size() == Size{.width = 640, .height = 480});
    CHECK(window.framebuffer_size().width > 0);
    CHECK(window.content_scale() > 0.0f);
    CHECK_FALSE(window.is_minimized());
    CHECK_FALSE(window.should_close());
    CHECK_FALSE(window.is_cursor_captured());
    CHECK(std::holds_alternative<platform::HeadlessHandle>(window.native_handle()));
}

TEST_CASE("Impossible window sizes are refused") {
    platform::Platform platform = headless_platform();
    for (const Size size : {Size{.width = 0, .height = 480}, Size{.width = 640, .height = 0},
                            Size{.width = platform::WindowDesc::k_max_size + 1, .height = 480}}) {
        const platform::Result<platform::Window> window = platform.create_window({.title = "Bad", .size = size});
        REQUIRE_FALSE(window.has_value());
        CHECK(window.error().code == platform::ErrorCode::InvalidArgument);
        CHECK(window.error().message.starts_with("window 'Bad': size"));
    }
}

TEST_CASE("Window ids are never reused") {
    platform::Platform platform = headless_platform();
    platform::WindowId first;
    {
        const platform::Window window = open(platform);
        first = window.id();
    }
    const platform::Window second = open(platform);
    const platform::Window third = open(platform);
    CHECK(second.id() != first);
    CHECK(third.id() != first);
    CHECK(third.id() != second.id());
}

TEST_CASE("A close request stands until it is cancelled, and is an event") {
    platform::Platform platform = headless_platform();
    platform::Window window = open(platform);
    platform.poll();

    window.request_close();
    CHECK(window.should_close());
    platform.poll();
    CHECK(count(platform.events(), platform::WindowCloseRequested{window.id()}) == 1);
    CHECK(window.should_close());

    window.cancel_close();
    CHECK_FALSE(window.should_close());
    platform.poll();
    CHECK(count(platform.events(), platform::WindowCloseRequested{window.id()}) == 0);
}

TEST_CASE("Closing the focused window reports the lost focus, so no key stays down") {
    platform::Platform platform = headless_platform();
    platform::Input input;
    input.keyboard.press(platform::Key::W);
    platform::WindowId id;
    {
        const platform::Window window = open(platform);
        platform.poll();
        REQUIRE(window.is_focused());
        id = window.id();
    }
    platform.poll();
    CHECK(count(platform.events(), platform::WindowUnfocused{id}) == 1);
    input.update(platform.events());
    CHECK_FALSE(input.keyboard.down(platform::Key::W));
}

TEST_CASE("Closing a window does not change the events being read") {
    platform::Platform platform = headless_platform();
    platform::Window window = open(platform);
    platform.poll();
    window.request_close();
    platform.poll();
    const std::span<const platform::Event> events = platform.events();
    const std::size_t size = events.size();
    const platform::Event request = platform::WindowCloseRequested{window.id()};
    {
        const platform::Window closed = std::move(window);
    }
    CHECK(platform.events().size() == size);
    CHECK(count(events, request) == 1);
}

TEST_CASE("The cursor can be captured and freed") {
    platform::Platform platform = headless_platform();
    platform::Window window = open(platform);
    window.set_cursor_captured(true);
    window.set_cursor_captured(true);
    CHECK(window.is_cursor_captured());
    window.set_cursor_captured(false);
    CHECK_FALSE(window.is_cursor_captured());
}

TEST_CASE("A moved window is the same window; assigning to one closes what it held") {
    platform::Platform platform = headless_platform();
    platform::Window first = open(platform);
    platform::Window second = open(platform);
    const platform::WindowId second_id = second.id();
    first = std::move(second);
    CHECK(first.id() == second_id);
    first.set_title("still works");
    first.set_visible(false);
    first.set_visible(true);
}

TEST_CASE("Every cursor shape can be shown") {
    platform::Platform platform = headless_platform();
    platform::Window window = open(platform);
    CHECK(window.cursor_shape() == platform::CursorShape::Arrow);
    for (std::size_t i = platform::k_cursor_shape_count; i-- > 0;) {
        const auto shape = static_cast<platform::CursorShape>(i);
        window.set_cursor_shape(shape);
        CHECK(window.cursor_shape() == shape);
    }
}
