#include "cursors.hpp"

#include <utility>

namespace bytee::platform::detail {

namespace {

int to_glfw(CursorShape shape) noexcept {
    switch (shape) {
    case CursorShape::Arrow: return GLFW_ARROW_CURSOR;
    case CursorShape::Text: return GLFW_IBEAM_CURSOR;
    case CursorShape::Hand: return GLFW_POINTING_HAND_CURSOR;
    case CursorShape::Crosshair: return GLFW_CROSSHAIR_CURSOR;
    case CursorShape::ResizeHorizontal: return GLFW_RESIZE_EW_CURSOR;
    case CursorShape::ResizeVertical: return GLFW_RESIZE_NS_CURSOR;
    case CursorShape::ResizeDiagonal: return GLFW_RESIZE_NWSE_CURSOR;
    case CursorShape::ResizeAntidiagonal: return GLFW_RESIZE_NESW_CURSOR;
    case CursorShape::ResizeAll: return GLFW_RESIZE_ALL_CURSOR;
    case CursorShape::NotAllowed: return GLFW_NOT_ALLOWED_CURSOR;
    }
    return GLFW_ARROW_CURSOR;
}

} // namespace

GLFWcursor* Cursors::get(CursorShape shape) noexcept {
    auto& cursor = cursors_[std::to_underlying(shape)];
    if (cursor == nullptr) {
        cursor.reset(glfwCreateStandardCursor(to_glfw(shape)));
    }
    return cursor.get();
}

} // namespace bytee::platform::detail
