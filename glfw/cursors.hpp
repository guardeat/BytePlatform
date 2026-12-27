#pragma once

#include "glfw.hpp"

#include <bytee/platform/cursor_shape.hpp>

#include <array>
#include <memory>

namespace bytee::platform::detail {

struct GlfwCursorDeleter {
    void operator()(GLFWcursor* cursor) const noexcept { glfwDestroyCursor(cursor); }
};

// The system's cursors, each created when it is first used.
class Cursors {
private:
    std::array<std::unique_ptr<GLFWcursor, GlfwCursorDeleter>, k_cursor_shape_count> cursors_;

public:
    // Null, which GLFW takes for the arrow, when the system has no such cursor.
    [[nodiscard]] GLFWcursor* get(CursorShape shape) noexcept;
};

} // namespace bytee::platform::detail
