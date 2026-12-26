// Programmer errors against platforms and windows.

#include "cases.hpp"

#include <bytee/platform/platform.hpp>
#include <bytee/platform/scripted.hpp>

#include <optional>
#include <thread>
#include <utility>

namespace platform = bytee::platform;

namespace bytee::tests::death {

void platform_before_window() {
    std::optional<platform::Platform> owner{*platform::Platform::create()};
    const platform::Window window = *owner->create_window();
    owner.reset();
}

void poll_on_another_thread() {
    platform::Platform owner = *platform::Platform::create();
    std::thread{[&owner] { owner.poll(); }}.join();
}

void window_on_another_thread() {
    platform::Platform owner = *platform::Platform::create();
    const platform::Window window = *owner.create_window();
    std::thread{[&window] { static_cast<void>(window.size()); }}.join();
}

void moved_from_window() {
    platform::Platform owner = *platform::Platform::create();
    platform::Window window = *owner.create_window();
    const platform::Window taken = std::move(window);
    static_cast<void>(window.size());
}

void negative_wait() {
    platform::Platform owner = *platform::Platform::create();
    owner.wait_for(-1.0f);
}

void push_window_change() {
    platform::Platform owner = *platform::Platform::create();
    const platform::Window window = *owner.create_window();
    platform::scripted::push_event(owner, platform::WindowFocused{window.id()});
}

} // namespace bytee::tests::death
