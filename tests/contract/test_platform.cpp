// What a platform does with any implementation: creation, polling, waiting, moving. Headless, so it runs anywhere.

#include <bytee/platform/bytee_platform.hpp>

#include <doctest/doctest.h>

#include <thread>
#include <type_traits>
#include <utility>

namespace platform = bytee::platform;

static_assert(!std::is_copy_constructible_v<platform::Platform>);
static_assert(std::is_nothrow_move_constructible_v<platform::Platform>);

TEST_CASE("A platform starts without events") {
    const platform::Result<platform::Platform> created = platform::Platform::create({.headless = true});
    REQUIRE(created.has_value());
    CHECK(created->events().empty());
}

TEST_CASE("Impossible event capacities are refused") {
    for (const auto capacity : {0u, platform::PlatformDesc::k_max_event_capacity + 1u}) {
        const auto created = platform::Platform::create({.event_capacity = capacity, .headless = true});
        REQUIRE_FALSE(created.has_value());
        CHECK(created.error().code == platform::ErrorCode::InvalidArgument);
        CHECK(created.error().message.starts_with("event capacity"));
    }
}

TEST_CASE("Polling and waiting for a time return without events") {
    platform::Result<platform::Platform> created = platform::Platform::create({.headless = true});
    REQUIRE(created.has_value());
    created->poll();
    CHECK(created->events().empty());
    created->wait_for(0.0f);
    created->wait_for(0.001f);
    CHECK(created->events().empty());
}

TEST_CASE("Waiting returns at once when something has already happened") {
    platform::Result<platform::Platform> created = platform::Platform::create({.headless = true});
    REQUIRE(created.has_value());
    platform::Result<platform::Window> window = created->create_window();
    REQUIRE(window.has_value());
    created->poll();
    window->request_close();
    created->wait();
    CHECK_FALSE(created->events().empty());
}

TEST_CASE("Another thread can end a wait") {
    platform::Result<platform::Platform> created = platform::Platform::create({.headless = true});
    REQUIRE(created.has_value());
    std::thread waker{[&created] { created->wake(); }};
    created->wait();
    waker.join();
}

TEST_CASE("Moving a platform keeps its windows") {
    platform::Result<platform::Platform> created = platform::Platform::create({.headless = true});
    REQUIRE(created.has_value());
    platform::Result<platform::Window> opened = created->create_window();
    REQUIRE(opened.has_value());
    platform::Platform moved = std::move(*created);
    platform::Window window = *std::move(opened); // declared after the platform, so closed before it
    window.request_close();
    moved.poll();
    CHECK(window.should_close());
    CHECK_FALSE(moved.events().empty());
}

TEST_CASE("The clipboard keeps text, beyond ASCII too") {
    platform::Result<platform::Platform> created = platform::Platform::create({.headless = true});
    REQUIRE(created.has_value());
    created->set_clipboard_text("Merhaba dünya");
    CHECK(created->clipboard_text() == "Merhaba dünya");
    created->set_clipboard_text("");
    CHECK(created->clipboard_text().value_or("").empty());
}
