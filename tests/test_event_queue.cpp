// detail/event_queue.hpp: order, capacity, and things happening while the user reads.

#include <bytee/platform/detail/event_queue.hpp>

#include <doctest/doctest.h>

#include <cstdint>

namespace platform = bytee::platform;

namespace {

platform::Event numbered(std::int32_t number) {
    return platform::KeyPressed{.scancode = number};
}

} // namespace

TEST_CASE("Published events keep their order and replace the previous ones") {
    platform::detail::EventQueue queue{4};
    CHECK(queue.published().empty());
    queue.push(numbered(1));
    queue.push(numbered(2));
    CHECK(queue.has_pending());
    CHECK(queue.published().empty());

    queue.publish();
    REQUIRE(queue.published().size() == 2);
    CHECK(queue.published()[0] == numbered(1));
    CHECK(queue.published()[1] == numbered(2));
    CHECK_FALSE(queue.has_pending());

    queue.publish();
    CHECK(queue.published().empty());
}

TEST_CASE("Events pushed while the user reads wait for the next publish") {
    platform::detail::EventQueue queue{4};
    queue.push(numbered(1));
    queue.publish();
    const auto reading = queue.published();
    queue.push(numbered(2));
    REQUIRE(reading.size() == 1);
    CHECK(reading[0] == numbered(1));
    queue.publish();
    REQUIRE(queue.published().size() == 1);
    CHECK(queue.published()[0] == numbered(2));
}

TEST_CASE("A full queue keeps the first events and ends with how many were lost") {
    platform::detail::EventQueue queue{2};
    for (std::int32_t i = 1; i <= 5; ++i) {
        queue.push(numbered(i));
    }
    queue.publish();
    REQUIRE(queue.published().size() == 3);
    CHECK(queue.published()[1] == numbered(2));
    CHECK(queue.published()[2] == platform::Event{platform::EventsLost{.count = 3}});

    queue.push(numbered(6)); // room again, and nothing is lost any more
    queue.publish();
    REQUIRE(queue.published().size() == 1);
    CHECK(queue.published()[0] == numbered(6));
}

TEST_CASE("A queue filled exactly loses nothing") {
    platform::detail::EventQueue queue{2};
    queue.push(numbered(1));
    queue.push(numbered(2));
    queue.publish();
    CHECK(queue.published().size() == 2);
}
