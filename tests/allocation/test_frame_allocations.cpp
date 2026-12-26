// Nothing allocates in a frame: polling, reading events, updating the input, and a full queue.

#include "allocation/allocation_counter.hpp"

#include <bytee/platform/bytee_platform.hpp>
#include <bytee/platform/scripted.hpp>

#include <doctest/doctest.h>

#include <cstddef>
#include <memory>

namespace platform = bytee::platform;

TEST_CASE("Counting works") {
    const bytee::tests::AllocationCounter counter;
    const auto number = std::make_unique<int>(1);
    const std::size_t count = counter.count();
    CHECK(*number == 1);
    CHECK(count == 1);
}

TEST_CASE("A frame allocates nothing, also when events are lost") {
    platform::Result<platform::Platform> created = platform::Platform::create({.event_capacity = 8});
    REQUIRE(created.has_value());
    platform::Result<platform::Window> window = created->create_window();
    REQUIRE(window.has_value());
    platform::Input input;

    const bytee::tests::AllocationCounter counter;
    std::size_t events = 0;
    for (int frame = 0; frame < 100; ++frame) {
        for (int i = 0; i < frame % 12; ++i) {
            platform::scripted::push_event(*created,
                                           platform::MouseMoved{.window = window->id(), .motion = {1.0f, 0.0f}});
        }
        window->request_close();
        created->poll();
        events += created->events().size();
        input.update(created->events());
    }
    const std::size_t count = counter.count();
    CHECK(count == 0);
    CHECK(events > 100);
}
