// error.hpp: Result<T> and make_error.

#include <bytee/platform/bytee_platform.hpp>

#include <doctest/doctest.h>

namespace platform = bytee::platform;

namespace {

platform::Result<int> positive_width(int width) {
    if (width <= 0) {
        return platform::make_error(platform::ErrorCode::InvalidArgument, "width {} is not positive", width);
    }
    return width;
}

} // namespace

TEST_CASE("Result carries either a value or a formatted error") {
    const platform::Result<int> good = positive_width(1280);
    REQUIRE(good.has_value());
    CHECK(*good == 1280);

    const platform::Result<int> bad = positive_width(-2);
    REQUIRE_FALSE(bad.has_value());
    CHECK(bad.error().code == platform::ErrorCode::InvalidArgument);
    CHECK(bad.error().message == "width -2 is not positive");
}

TEST_CASE("Error codes have readable names") {
    CHECK(platform::to_string(platform::ErrorCode::InvalidArgument) == "invalid argument");
    CHECK(platform::to_string(platform::ErrorCode::AlreadyExists) == "already exists");
    CHECK(platform::to_string(platform::ErrorCode::Unavailable) == "unavailable");
    CHECK(platform::to_string(platform::ErrorCode::SystemFailure) == "system failure");
}
