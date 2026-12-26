// Nothing of ours or GLFW's allocates in a frame. Headless; what the operating system allocates while it hands out
// events of real windows is its own business (docs/architecture.md §10).

#include "allocation/allocation_counter.hpp"
#include "platform_impl.hpp"

#include <bytee/platform/bytee_platform.hpp>
#include <bytee/platform/detail/impl_access.hpp>

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdlib>

namespace platform = bytee::platform;

TEST_CASE("A frame allocates nothing, neither through operator new nor in GLFW") {
    std::size_t glfw_allocations = 0;
    const GLFWallocator allocator{
        .allocate =
            [](std::size_t size, void* count) {
                ++*static_cast<std::size_t*>(count);
                return std::malloc(size);
            },
        .reallocate =
            [](void* block, std::size_t size, void* count) {
                ++*static_cast<std::size_t*>(count);
                return std::realloc(block, size);
            },
        .deallocate = [](void* block, void*) { std::free(block); },
        .user = &glfw_allocations,
    };
    glfwInitAllocator(&allocator); // used from the next glfwInit on
    {
        platform::Result<platform::Platform> created = platform::Platform::create({.headless = true});
        REQUIRE(created.has_value());
        platform::Result<platform::Window> window = created->create_window();
        REQUIRE(window.has_value());
        CHECK(glfw_allocations > 0); // counting works
        GLFWwindow* handle = platform::detail::ImplAccess::get(*window).handle.get();
        platform::Input input;

        const std::size_t glfw_before = glfw_allocations;
        const bytee::tests::AllocationCounter counter;
        std::size_t events = 0;
        for (int frame = 0; frame < 100; ++frame) {
            glfwSetWindowSize(handle, 640 + frame, 480);
            created->poll();
            events += created->events().size();
            input.update(created->events());
        }
        const std::size_t ours = counter.count();
        const std::size_t glfw = glfw_allocations - glfw_before;
        CHECK(ours == 0);
        CHECK(glfw == 0);
        CHECK(events >= 100);
    }
    glfwInitAllocator(nullptr);
}
