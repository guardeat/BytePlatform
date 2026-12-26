#pragma once

#include <bytee/platform/event.hpp>
#include <bytee/platform/input.hpp>
#include <bytee/platform/window.hpp>

#include <span>

namespace bytee::samples {

// A Dear ImGui context fed from one window's events, in place of ImGui's own GLFW backend. One at a time: ImGui's
// current context is global. While the window has captured the cursor, the mouse is not the UI's.
//
//   platform.poll();
//   ui.begin_frame(window, platform.events(), seconds); // then ImGui's widgets, ImGui::Render()
//   game_input.begin_frame();
//   for (const platform::Event& event : platform.events()) {
//       if (!ui.consumes(event)) { game_input.apply(event); }
//   }
class ImGuiBridge {
private:
    platform::Input input_; // for the modifier keys

public:
    ImGuiBridge();
    ImGuiBridge(const ImGuiBridge&) = delete;
    ImGuiBridge& operator=(const ImGuiBridge&) = delete;
    ~ImGuiBridge();

    void begin_frame(const platform::Window& window, std::span<const platform::Event> events, float seconds);
    // Whether the UI wants this event for itself: typing into a field, clicking a widget. Releases, focus changes and
    // lost events are for everyone, or keys would stay down.
    [[nodiscard]] bool consumes(const platform::Event& event) const;

private:
    void feed(const platform::Event& event);
};

} // namespace bytee::samples
