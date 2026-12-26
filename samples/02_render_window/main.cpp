// ByteRender in a BytePlatform window, with Dear ImGui fed from our events. Whatever the UI does not take reaches the
// "game": scrolling outside the UI changes the background's brightness, Alt+Enter goes to fullscreen and back, Escape
// ends the program.
//
//   02_render_window [--frames N]   (ends after N drawn frames, for automated runs)

#include "imgui_bridge.hpp"
#include "renderer.hpp"

#include <bytee/platform/bytee_platform.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <frame_limit.hpp>
#include <imgui.h>
#include <optional>
#include <string>

namespace platform = bytee::platform;
namespace core = bytee::core;
using bytee::samples::ImGuiBridge;
using bytee::samples::Renderer;

namespace {

struct State {
    bytee::render::rhi::ClearColor background{0.02f, 0.02f, 0.03f, 1.0f};
    std::array<char, 64> text{};
    bool show_demo = false;
};

void build_ui(State& state, platform::Window& window, const Renderer& renderer) {
    const float fps = ImGui::GetIO().Framerate;
    ImGui::SetNextWindowPos({16.0f, 16.0f}, ImGuiCond_FirstUseEver);
    ImGui::Begin("BytePlatform", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::TextUnformatted(std::string{renderer.adapter_name()}.c_str());
    ImGui::Text("%u x %u points, %u x %u pixels", window.size().width, window.size().height,
                window.framebuffer_size().width, window.framebuffer_size().height);
    ImGui::Text("%.2f ms (%.0f FPS)", static_cast<double>(1000.0f / fps), static_cast<double>(fps));
    ImGui::ColorEdit3("Background", &state.background.r);
    ImGui::InputText("Text", state.text.data(), state.text.size());
    ImGui::Checkbox("ImGui demo window", &state.show_demo);
    ImGui::End();
    if (state.show_demo) {
        ImGui::ShowDemoWindow(&state.show_demo);
    }
}

void toggle_fullscreen(platform::Window& window) {
    if (window.is_fullscreen()) {
        window.leave_fullscreen();
    } else if (const platform::Result<void> entered = window.enter_fullscreen(); !entered) {
        std::fprintf(stderr, "%s\n", entered.error().message.c_str());
    }
}

void play(State& state, platform::Window& window, const platform::Input& input) {
    const float brighter = 0.02f * input.mouse.scroll().y;
    for (float* channel : {&state.background.r, &state.background.g, &state.background.b}) {
        *channel = std::clamp(*channel + brighter, 0.0f, 1.0f);
    }
    const bool alt = input.keyboard.down(platform::Key::LeftAlt) || input.keyboard.down(platform::Key::RightAlt);
    if (alt && input.keyboard.pressed(platform::Key::Enter)) {
        toggle_fullscreen(window);
    }
    if (input.keyboard.pressed(platform::Key::Escape)) {
        window.request_close();
    }
}

core::Result<void> run(platform::Platform& platform, platform::Window& window, core::Logger& logger,
                       std::optional<std::uint64_t> max_frames) {
    ImGuiBridge ui;
    core::Result<Renderer> renderer =
        bytee::samples::create_renderer(logger, window.native_handle(), window.framebuffer_size());
    if (!renderer) {
        return std::move(renderer).error();
    }
    platform::Input input;
    platform::FrameClock clock;
    State state;
    bool drawn = true;
    for (std::uint64_t frames = 0; !window.should_close() && frames != max_frames; frames += drawn ? 1 : 0) {
        if (drawn) {
            platform.poll();
        } else {
            platform.wait(); // minimized: sleep until something happens
        }
        ui.begin_frame(window, platform.events(), clock.tick());
        build_ui(state, window, *renderer);
        ImGui::Render();

        input.begin_frame();
        for (const platform::Event& event : platform.events()) {
            if (!ui.consumes(event)) {
                input.apply(event);
            }
        }
        play(state, window, input);

        core::Result<bool> result = renderer->draw(window.framebuffer_size(), state.background);
        if (!result) {
            return std::move(result).error();
        }
        drawn = *result;
    }
    return {};
}

} // namespace

int main(int argc, char** argv) {
    core::ConsoleLogSink sink;
    core::Logger logger{sink, core::LogLevel::Info};
    platform::Result<platform::Platform> platform = platform::Platform::create();
    if (!platform) {
        logger.error("{}", platform.error().message);
        return 1;
    }
    platform::Result<platform::Window> window = platform->create_window({.title = "BytePlatform + ByteRender"});
    if (!window) {
        logger.error("{}", window.error().message);
        return 1;
    }
    if (const core::Result<void> ran = run(*platform, *window, logger, bytee::samples::frame_limit(argc, argv)); !ran) {
        logger.error("{}", ran.error().message());
        return 1;
    }
    return 0;
}
