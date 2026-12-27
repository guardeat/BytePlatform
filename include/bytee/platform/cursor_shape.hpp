#pragma once

#include <cstddef>
#include <cstdint>
#include <utility>

namespace bytee::platform {

// The system's own cursors.
enum class CursorShape : std::uint8_t {
    Arrow,
    Text, // over text that can be selected
    Hand, // over a link
    Crosshair,
    ResizeHorizontal,   // left and right
    ResizeVertical,     // up and down
    ResizeDiagonal,     // top left to bottom right
    ResizeAntidiagonal, // top right to bottom left
    ResizeAll,
    NotAllowed,
};

inline constexpr std::size_t k_cursor_shape_count = std::to_underlying(CursorShape::NotAllowed) + 1;

} // namespace bytee::platform
