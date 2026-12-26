// The engine functions for monitors and fullscreen windows on GLFW.

#include "engine.hpp"
#include "platform_impl.hpp"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>

namespace bytee::platform::detail {

namespace {

// The primary one first.
std::span<GLFWmonitor* const> connected_monitors() noexcept {
    int count = 0;
    GLFWmonitor* const* monitors = glfwGetMonitors(&count);
    return {monitors, static_cast<std::size_t>(count)};
}

// A monitor's id is kept in its GLFW user pointer (as a number, it points nowhere): GLFW keeps the monitor's object
// exactly as long as it stays connected, and a new object starts with null.
MonitorId id_of(PlatformCore& platform, GLFWmonitor* monitor) noexcept {
    const auto value = std::bit_cast<std::uintptr_t>(glfwGetMonitorUserPointer(monitor));
    if (value != 0) {
        return MonitorId{static_cast<std::uint32_t>(value)};
    }
    const MonitorId id = platform.next_monitor_id();
    glfwSetMonitorUserPointer(monitor, std::bit_cast<void*>(std::uintptr_t{id.value()}));
    return id;
}

Monitor describe(PlatformCore& platform, GLFWmonitor* monitor, const GLFWvidmode& mode) {
    Monitor result{
        .id = id_of(platform, monitor), .name = glfwGetMonitorName(monitor), .size = to_size(mode.width, mode.height)};
    glfwGetMonitorContentScale(monitor, &result.scale, nullptr);
    if (mode.refreshRate > 0) {
        result.refresh_rate = static_cast<std::uint32_t>(mode.refreshRate);
    }
    return result;
}

Placement placement_of(GLFWwindow* window) noexcept {
    Placement placement; // Wayland tells no position: it stays 0
    glfwGetWindowPos(window, &placement.x, &placement.y);
    glfwGetWindowSize(window, &placement.width, &placement.height);
    return placement;
}

std::int64_t shared_area(const Placement& a, const Placement& b) noexcept {
    const std::int64_t width = std::min(a.x + a.width, b.x + b.width) - std::max(a.x, b.x);
    const std::int64_t height = std::min(a.y + a.height, b.y + b.height) - std::max(a.y, b.y);
    return std::max<std::int64_t>(width, 0) * std::max<std::int64_t>(height, 0);
}

// The monitor that shows most of the window; the primary one if none does. Null without monitors.
GLFWmonitor* monitor_under(GLFWwindow* window) noexcept {
    const Placement place = placement_of(window);
    GLFWmonitor* best = glfwGetPrimaryMonitor();
    std::int64_t best_area = 0;
    for (GLFWmonitor* monitor : connected_monitors()) {
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        if (mode == nullptr) {
            continue;
        }
        Placement screen{.width = mode->width, .height = mode->height};
        glfwGetMonitorPos(monitor, &screen.x, &screen.y);
        if (const std::int64_t area = shared_area(place, screen); area > best_area) {
            best = monitor;
            best_area = area;
        }
    }
    return best;
}

GLFWmonitor* find(PlatformCore& platform, MonitorId id) noexcept {
    const std::span<GLFWmonitor* const> monitors = connected_monitors();
    const auto found = std::ranges::find_if(
        monitors, [&platform, id](GLFWmonitor* monitor) { return id_of(platform, monitor) == id; });
    return found == monitors.end() ? nullptr : *found;
}

// After the window went to or from fullscreen.
void after_switch(WindowImpl& impl) noexcept {
    report_current_size(impl); // not every system calls back for it
    if (!impl.core.cursor_captured) {
        impl.cursor.lose(); // the window moved under the cursor, which is no motion
    }
}

} // namespace

namespace engine {

std::vector<Monitor> monitors(PlatformImpl& impl) {
    std::vector<Monitor> result;
    for (GLFWmonitor* monitor : connected_monitors()) {
        if (const GLFWvidmode* mode = glfwGetVideoMode(monitor)) {
            result.push_back(describe(impl.core, monitor, *mode));
        }
    }
    return result;
}

Result<void> enter_fullscreen(WindowImpl& impl, std::optional<MonitorId> id) {
    GLFWwindow* window = impl.handle.get();
    GLFWmonitor* monitor = id ? find(impl.core.platform(), *id) : monitor_under(window);
    const GLFWvidmode* mode = monitor == nullptr ? nullptr : glfwGetVideoMode(monitor);
    if (mode == nullptr) {
        return make_error(ErrorCode::Unavailable, "fullscreen: the monitor is not connected");
    }
    if (!impl.core.fullscreen) {
        impl.windowed = {.place = placement_of(window),
                         .resizable = glfwGetWindowAttrib(window, GLFW_RESIZABLE) == GLFW_TRUE};
        if (glfwGetWindowAttrib(window, GLFW_VISIBLE) == GLFW_FALSE) {
            glfwShowWindow(window); // first: GLFW ignores it for fullscreen windows
        }
    }
    cover_monitor(window, monitor, *mode);
    after_switch(impl);
    return {};
}

void leave_fullscreen(WindowImpl& impl) {
    uncover_monitor(impl.handle.get(), impl.windowed);
    after_switch(impl);
}

} // namespace engine

} // namespace bytee::platform::detail
