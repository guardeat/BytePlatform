#pragma once

#include <bytee/platform/cursor_shape.hpp>
#include <bytee/platform/key.hpp>

#include <imgui.h>

namespace bytee::samples {

[[nodiscard]] ImGuiKey to_imgui(platform::Key key) noexcept;
[[nodiscard]] ImGuiMouseButton to_imgui(platform::MouseButton button) noexcept;
[[nodiscard]] platform::CursorShape to_shape(ImGuiMouseCursor cursor) noexcept;

} // namespace bytee::samples
