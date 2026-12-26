#pragma once

#include <bytee/platform/key.hpp>

#include <imgui.h>

namespace bytee::samples {

[[nodiscard]] ImGuiKey to_imgui(platform::Key key) noexcept;
[[nodiscard]] ImGuiMouseButton to_imgui(platform::MouseButton button) noexcept;

} // namespace bytee::samples
