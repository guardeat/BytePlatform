#pragma once

// Input: what is held, pressed and moved now, computed from events alone. A plain value: it knows no window and no
// platform, allocates nothing, and can be copied to another thread or kept.
//
//   Input input;
//   // every frame:
//   input.update(events);
//   if (input.keyboard.pressed(Key::Space)) { jump(); }
//
// `pressed` and `released` last one frame, from one update to the next. A frame that runs several fixed simulation
// steps, or none, reads them once and remembers them for the step that uses them.

#include <bytee/platform/event.hpp>
#include <bytee/platform/gamepad.hpp>
#include <bytee/platform/keyboard.hpp>
#include <bytee/platform/mouse.hpp>

#include <span>
#include <type_traits>

namespace bytee::platform {

struct Input {
    Keyboard keyboard;
    Mouse mouse;
    Gamepads gamepads;

    // A new frame with these events: begin_frame, then apply for each.
    void update(std::span<const Event> events) noexcept;

    // The two halves of update, for passing on only some events (a UI took the others). Always pass on releases,
    // WindowUnfocused and EventsLost, or keys stay down.
    void begin_frame() noexcept;
    void apply(const Event& event) noexcept;
};

static_assert(std::is_trivially_copyable_v<Input>);

} // namespace bytee::platform
