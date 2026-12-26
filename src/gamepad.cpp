#include <bytee/platform/config.hpp>
#include <bytee/platform/gamepad.hpp>

#include <algorithm>

namespace bytee::platform {

const Gamepad* Gamepads::find(GamepadId id) const noexcept {
    const std::span<const Gamepad> gamepads = all();
    const auto found = std::ranges::find(gamepads, id, &Gamepad::id);
    return found == gamepads.end() ? nullptr : &*found;
}

void Gamepads::begin_frame() noexcept {
    for (Gamepad& gamepad : std::span{gamepads_}.first(count_)) {
        gamepad.begin_frame();
    }
}

Gamepad* Gamepads::connect(GamepadId id) noexcept {
    const std::span<Gamepad> gamepads = std::span{gamepads_}.first(count_);
    if (const auto found = std::ranges::find(gamepads, id, &Gamepad::id); found != gamepads.end()) {
        return &*found;
    }
    if (count_ == k_capacity) {
        return nullptr;
    }
    Gamepad& added = gamepads_[count_++];
    added = Gamepad{id};
    return &added;
}

void Gamepads::disconnect(GamepadId id) noexcept {
    // Moves the ones after it forward: the order stays.
    count_ -= std::ranges::remove(std::span{gamepads_}.first(count_), id, &Gamepad::id).size();
}

math::Vec2 apply_dead_zone(math::Vec2 stick, float radius) noexcept {
    BYTEE_PLATFORM_ASSERT(radius >= 0.0f && radius < 1.0f, "dead zone radius {} is not in [0, 1)", radius);
    const float length = math::length(stick);
    if (length <= radius) {
        return {};
    }
    const float scaled = std::min((length - radius) / (1.0f - radius), 1.0f);
    return stick * (scaled / length);
}

} // namespace bytee::platform
