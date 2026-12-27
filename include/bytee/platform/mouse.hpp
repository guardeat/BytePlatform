#pragma once

#include <bytee/math/vec.hpp>
#include <bytee/platform/detail/button_states.hpp>
#include <bytee/platform/ids.hpp>
#include <bytee/platform/key.hpp>

#include <optional>

namespace bytee::platform {

// The mouse now and during this frame. Part of Input, which keeps it up to date from events.
class Mouse {
private:
    detail::ButtonStates<MouseButton, k_mouse_button_count> buttons_;
    std::optional<WindowId> window_;
    math::Vec2 position_;
    math::Vec2 motion_;
    math::Vec2 scroll_;

public:
    [[nodiscard]] bool down(MouseButton button) const noexcept { return buttons_[button].down; }
    [[nodiscard]] bool pressed(MouseButton button) const noexcept { return buttons_[button].pressed; }
    [[nodiscard]] bool released(MouseButton button) const noexcept { return buttons_[button].released; }

    // The window the mouse is over (none: over none of them, or it has not moved yet), and where it was last: points
    // from the window's top left, y down.
    [[nodiscard]] std::optional<WindowId> window() const noexcept { return window_; }
    [[nodiscard]] math::Vec2 position() const noexcept { return position_; }
    // All the motion of this frame, in points: right and down are positive. For mouse look.
    [[nodiscard]] math::Vec2 motion() const noexcept { return motion_; }
    // All the scrolling of this frame, in wheel notches: right and up are positive.
    [[nodiscard]] math::Vec2 scroll() const noexcept { return scroll_; }

    void begin_frame() noexcept {
        buttons_.begin_frame();
        motion_ = {};
        scroll_ = {};
    }
    void press(MouseButton button) noexcept { buttons_.press(button); }
    void release(MouseButton button) noexcept { buttons_.release(button); }
    void release_all() noexcept { buttons_.release_all(); }
    void move(WindowId window, math::Vec2 position, math::Vec2 motion) noexcept {
        window_ = window;
        position_ = position;
        motion_ = motion_ + motion;
    }
    void leave(WindowId window) noexcept {
        if (window_ == window) { // it may be over another one already
            window_.reset();
        }
    }
    void scroll_by(math::Vec2 scroll) noexcept { scroll_ = scroll_ + scroll; }
};

} // namespace bytee::platform
