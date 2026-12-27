#include <bytee/platform/input.hpp>

#include <variant>

namespace bytee::platform {

namespace {

// One function per event, also for those that do not change the input: a new kind of event has to be decided here.
struct ApplyEvent {
    Input& input;

    void operator()(const WindowCloseRequested&) const noexcept {}
    void operator()(const WindowResized&) const noexcept {}
    void operator()(const WindowScaleChanged&) const noexcept {}
    void operator()(const WindowFocused&) const noexcept {}
    void operator()(const WindowMinimized&) const noexcept {}
    void operator()(const WindowRestored&) const noexcept {}
    void operator()(const TextEntered&) const noexcept {}

    // From here on nobody tells us about releases. Gamepads do not depend on the focus.
    void operator()(const WindowUnfocused&) const noexcept {
        input.keyboard.release_all();
        input.mouse.release_all();
    }

    void operator()(const KeyPressed& event) const noexcept {
        if (event.key && !event.repeat) {
            input.keyboard.press(*event.key);
        }
    }
    void operator()(const KeyReleased& event) const noexcept {
        if (event.key) {
            input.keyboard.release(*event.key);
        }
    }

    void operator()(const MouseMoved& event) const noexcept {
        input.mouse.move(event.window, event.position, event.motion);
    }
    void operator()(const MouseLeft& event) const noexcept { input.mouse.leave(event.window); }
    void operator()(const MouseButtonPressed& event) const noexcept { input.mouse.press(event.button); }
    void operator()(const MouseButtonReleased& event) const noexcept { input.mouse.release(event.button); }
    void operator()(const MouseScrolled& event) const noexcept { input.mouse.scroll_by(event.scroll); }

    // Any event of a gamepad connects it: this input may have started after it was connected, or lost that event.
    void operator()(const GamepadConnected& event) const noexcept { input.gamepads.connect(event.gamepad); }
    void operator()(const GamepadDisconnected& event) const noexcept { input.gamepads.disconnect(event.gamepad); }
    void operator()(const GamepadButtonPressed& event) const noexcept {
        if (Gamepad* gamepad = input.gamepads.connect(event.gamepad)) {
            gamepad->press(event.button);
        }
    }
    void operator()(const GamepadButtonReleased& event) const noexcept {
        if (Gamepad* gamepad = input.gamepads.connect(event.gamepad)) {
            gamepad->release(event.button);
        }
    }
    void operator()(const GamepadStickMoved& event) const noexcept {
        if (Gamepad* gamepad = input.gamepads.connect(event.gamepad)) {
            gamepad->move(event.stick, event.position);
        }
    }
    void operator()(const GamepadTriggerMoved& event) const noexcept {
        if (Gamepad* gamepad = input.gamepads.connect(event.gamepad)) {
            gamepad->move(event.trigger, event.position);
        }
    }

    // Releases may be among the lost events, and disconnections: nothing stays down, and gamepads come back with
    // their next event.
    void operator()(const EventsLost&) const noexcept {
        input.keyboard.release_all();
        input.mouse.release_all();
        input.gamepads.disconnect_all();
    }
};

} // namespace

void Input::update(std::span<const Event> events) noexcept {
    begin_frame();
    for (const Event& event : events) {
        apply(event);
    }
}

void Input::begin_frame() noexcept {
    keyboard.begin_frame();
    mouse.begin_frame();
    gamepads.begin_frame();
}

void Input::apply(const Event& event) noexcept {
    std::visit(ApplyEvent{*this}, event);
}

} // namespace bytee::platform
