#pragma once

#include <bytee/platform/detail/button_states.hpp>
#include <bytee/platform/key.hpp>

namespace bytee::platform {

// The keys now and during this frame. Part of Input, which keeps it up to date from events.
class Keyboard {
private:
    detail::ButtonStates<Key, k_key_count> keys_;

public:
    // Held now.
    [[nodiscard]] bool down(Key key) const noexcept { return keys_[key].down; }
    // Went down / up during this frame. A key tapped within one frame is both, and not down.
    [[nodiscard]] bool pressed(Key key) const noexcept { return keys_[key].pressed; }
    [[nodiscard]] bool released(Key key) const noexcept { return keys_[key].released; }

    void begin_frame() noexcept { keys_.begin_frame(); }
    void press(Key key) noexcept { keys_.press(key); }
    void release(Key key) noexcept { keys_.release(key); }
    void release_all() noexcept { keys_.release_all(); }
};

} // namespace bytee::platform
