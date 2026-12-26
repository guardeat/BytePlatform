// frame_clock.hpp: the time from frame to frame.

#include <bytee/platform/frame_clock.hpp>

#include <doctest/doctest.h>

#include <chrono>

using bytee::platform::FrameClock;
using namespace std::chrono_literals;

TEST_CASE("A frame lasts from tick to tick; the first lasts nothing") {
    FrameClock clock;
    const FrameClock::Clock::time_point start{100s};
    CHECK(clock.tick(start) == 0.0f);
    CHECK(clock.tick(start + 16ms) == doctest::Approx(0.016f));
    CHECK(clock.tick(start + 26ms) == doctest::Approx(0.010f));
    CHECK(clock.tick(start + 26ms) == 0.0f);
}

TEST_CASE("Long frames are cut, and the next one is measured from their end") {
    FrameClock clock{0.05f};
    const FrameClock::Clock::time_point start{100s};
    CHECK(clock.tick(start) == 0.0f);
    CHECK(clock.tick(start + 10s) == 0.05f);
    CHECK(clock.tick(start + 10s + 20ms) == doctest::Approx(0.020f));
}

TEST_CASE("Time that goes backwards is no time") {
    FrameClock clock;
    const FrameClock::Clock::time_point start{100s};
    CHECK(clock.tick(start) == 0.0f);
    CHECK(clock.tick(start - 1s) == 0.0f);
}

TEST_CASE("The steady clock is the default") {
    FrameClock clock;
    CHECK(clock.tick() == 0.0f);
    CHECK(clock.tick() >= 0.0f);
}
