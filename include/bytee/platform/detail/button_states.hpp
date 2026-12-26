#pragma once

// What "down", "pressed" and "released" mean, once for keys, mouse buttons and gamepad buttons.

#include <bytee/platform/config.hpp>

#include <array>
#include <cstddef>
#include <type_traits>
#include <utility>

namespace bytee::platform::detail {

// Button_: an enum whose values are 0 .. Count_ - 1.
template <class Button_, std::size_t Count_>
    requires std::is_enum_v<Button_>
class ButtonStates {
public:
    struct State {
        bool down = false;     // held now
        bool pressed = false;  // went down since begin_frame
        bool released = false; // went up since begin_frame
    };

private:
    std::array<State, Count_> states_{};

public:
    [[nodiscard]] const State& operator[](Button_ button) const noexcept { return states_[index(button)]; }

    void begin_frame() noexcept {
        for (State& state : states_) {
            state.pressed = false;
            state.released = false;
        }
    }

    // Pressing what is down, or releasing what is up, changes nothing.
    void press(Button_ button) noexcept {
        State& state = states_[index(button)];
        state.pressed = state.pressed || !state.down;
        state.down = true;
    }
    void release(Button_ button) noexcept { release(states_[index(button)]); }
    void release_all() noexcept {
        for (State& state : states_) {
            release(state);
        }
    }

private:
    static void release(State& state) noexcept {
        state.released = state.released || state.down;
        state.down = false;
    }

    [[nodiscard]] static std::size_t index(Button_ button) noexcept {
        const auto value = static_cast<std::size_t>(std::to_underlying(button));
        BYTEE_PLATFORM_ASSERT(value < Count_, "button {} out of range [0, {})", value, Count_);
        return value;
    }
};

} // namespace bytee::platform::detail
