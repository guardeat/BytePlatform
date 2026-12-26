#pragma once

// A headless GLFW platform with one window, and the GLFW window behind it.

#include "platform_impl.hpp"

#include <bytee/platform/bytee_platform.hpp>
#include <bytee/platform/detail/impl_access.hpp>

#include <doctest/doctest.h>

#include <algorithm>
#include <ranges>
#include <utility>
#include <vector>

namespace bytee::tests {

inline platform::Platform headless_platform() {
    platform::Result<platform::Platform> created = platform::Platform::create({.headless = true});
    REQUIRE(created.has_value());
    return *std::move(created);
}

inline bool contains(const std::vector<platform::Event>& events, const platform::Event& event) {
    return std::ranges::find(events, event) != events.end();
}

struct Scene {
    platform::Platform platform = headless_platform();
    platform::Window window;

    Scene()
        : window(open(platform)) {
        platform.poll();
        platform.poll(); // the events of opening it are gone
    }

    [[nodiscard]] static platform::Window open(platform::Platform& platform) {
        platform::Result<platform::Window> opened = platform.create_window({.size = {.width = 640, .height = 480}});
        REQUIRE(opened.has_value());
        return *std::move(opened);
    }
    [[nodiscard]] GLFWwindow* glfw() { return platform::detail::ImplAccess::get(window).handle.get(); }
    [[nodiscard]] std::vector<platform::Event> next_events() {
        platform.poll();
        return platform.events() | std::ranges::to<std::vector>();
    }
};

} // namespace bytee::tests
