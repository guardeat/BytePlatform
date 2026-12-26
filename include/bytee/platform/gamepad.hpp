#pragma once

#include <bytee/math/vec.hpp>
#include <bytee/platform/detail/button_states.hpp>
#include <bytee/platform/ids.hpp>
#include <bytee/platform/key.hpp>

#include <array>
#include <cstddef>
#include <span>
#include <utility>

namespace bytee::platform {

// One connected gamepad now and during this frame.
class Gamepad {
private:
    GamepadId id_;
    detail::ButtonStates<GamepadButton, k_gamepad_button_count> buttons_;
    std::array<math::Vec2, k_gamepad_stick_count> sticks_{};
    std::array<float, k_gamepad_trigger_count> triggers_{};

public:
    Gamepad() noexcept = default;
    explicit Gamepad(GamepadId id) noexcept
        : id_(id) {}

    [[nodiscard]] GamepadId id() const noexcept { return id_; }

    [[nodiscard]] bool down(GamepadButton button) const noexcept { return buttons_[button].down; }
    [[nodiscard]] bool pressed(GamepadButton button) const noexcept { return buttons_[button].pressed; }
    [[nodiscard]] bool released(GamepadButton button) const noexcept { return buttons_[button].released; }

    // Each axis in [-1, 1]: right and up are positive. Raw: a stick at rest is rarely at 0 (apply_dead_zone).
    [[nodiscard]] math::Vec2 stick(GamepadStick stick) const noexcept { return sticks_[std::to_underlying(stick)]; }
    // [0, 1], 0: released.
    [[nodiscard]] float trigger(GamepadTrigger trigger) const noexcept {
        return triggers_[std::to_underlying(trigger)];
    }

    void begin_frame() noexcept { buttons_.begin_frame(); }
    void press(GamepadButton button) noexcept { buttons_.press(button); }
    void release(GamepadButton button) noexcept { buttons_.release(button); }
    void move(GamepadStick stick, math::Vec2 position) noexcept { sticks_[std::to_underlying(stick)] = position; }
    void move(GamepadTrigger trigger, float position) noexcept { triggers_[std::to_underlying(trigger)] = position; }
};

// The connected gamepads, in the order they were connected:
//   for (const Gamepad& gamepad : input.gamepads) { ... }
class Gamepads {
public:
    static constexpr std::size_t k_capacity = 16;

private:
    std::array<Gamepad, k_capacity> gamepads_{};
    std::size_t count_ = 0;

public:
    [[nodiscard]] std::span<const Gamepad> all() const noexcept { return std::span{gamepads_}.first(count_); }
    [[nodiscard]] auto begin() const noexcept { return all().begin(); }
    [[nodiscard]] auto end() const noexcept { return all().end(); }
    [[nodiscard]] std::size_t size() const noexcept { return count_; }
    [[nodiscard]] bool empty() const noexcept { return count_ == 0; }
    // Null when it is not connected.
    [[nodiscard]] const Gamepad* find(GamepadId id) const noexcept;

    void begin_frame() noexcept;
    // The gamepad `id`, added when it is not there yet. Null when k_capacity others are connected.
    Gamepad* connect(GamepadId id) noexcept;
    void disconnect(GamepadId id) noexcept;
    void disconnect_all() noexcept { count_ = 0; }
};

// `stick` without the noise around its rest position: zero within `radius` (in [0, 1), asserted), then growing from 0
// to length 1 at the edge. The direction stays, and the result is never longer than 1.
[[nodiscard]] math::Vec2 apply_dead_zone(math::Vec2 stick, float radius) noexcept;

} // namespace bytee::platform
