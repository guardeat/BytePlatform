// ids.hpp: strong ids.

#include <bytee/platform/ids.hpp>

#include <doctest/doctest.h>

#include <type_traits>

namespace platform = bytee::platform;

static_assert(!std::is_same_v<platform::WindowId, platform::GamepadId>);
static_assert(!std::is_convertible_v<int, platform::WindowId>);

TEST_CASE("A default-constructed id is invalid; others compare by value") {
    CHECK_FALSE(platform::WindowId{}.is_valid());
    const platform::WindowId first{1};
    const platform::WindowId second{2};
    CHECK(first.is_valid());
    CHECK(first == platform::WindowId{1});
    CHECK(first != second);
    CHECK(first < second);
}
