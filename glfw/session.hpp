#pragma once

// GLFW's process-wide state, owned by one object at a time (docs/architecture.md §10).

#include <bytee/platform/error.hpp>

#include <string_view>
#include <utility>

namespace bytee::platform::detail {

// The error of the GLFW call that just failed, with GLFW's own text.
[[nodiscard]] Error glfw_error(std::string_view what);

// GLFW, initialized; terminated when destroyed. Move-only.
class GlfwSession {
private:
    bool active_ = false;

public:
    // AlreadyExists while another session is alive: they would take each other's events.
    [[nodiscard]] static Result<GlfwSession> open(bool headless);

    GlfwSession(GlfwSession&& other) noexcept
        : active_(std::exchange(other.active_, false)) {}
    GlfwSession& operator=(GlfwSession&&) = delete;
    GlfwSession(const GlfwSession&) = delete;
    GlfwSession& operator=(const GlfwSession&) = delete;
    ~GlfwSession();

private:
    GlfwSession() noexcept
        : active_(true) {}
};

} // namespace bytee::platform::detail
