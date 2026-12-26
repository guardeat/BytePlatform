#pragma once

// Everything ByteRender in this sample. It knows BytePlatform's sizes and native handles, not its windows.

#include <bytee/core/log.hpp>
#include <bytee/core/result.hpp>
#include <bytee/platform/native_handle.hpp>
#include <bytee/platform/size.hpp>
#include <bytee/render/graph/render_graph.hpp>
#include <bytee/render/rhi/instance_factory.hpp>

#include <imgui_pass.hpp>
#include <memory>
#include <string_view>
#include <triangle_pass.hpp>

namespace bytee::samples {

// The one place where the two libraries meet.
[[nodiscard]] render::rhi::NativeWindow to_native_window(const platform::NativeHandle& handle) noexcept;

// Draws a triangle and Dear ImGui's current draw data into a window.
class Renderer {
private:
    render::rhi::Instance instance_;              // in the order they need each other
    std::unique_ptr<render::rhi::Device> device_; // the passes and the graph point to it
    render::rhi::Swapchain swapchain_;
    render::RenderGraph graph_;
    TrianglePass triangle_;
    ImGuiPass imgui_;

public:
    Renderer(Renderer&&) noexcept = default;
    Renderer& operator=(Renderer&&) = delete;
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    ~Renderer();

    // False: there is nothing to draw to (the window is minimized). `framebuffer`: pixels.
    [[nodiscard]] core::Result<bool> draw(platform::Size framebuffer, const render::rhi::ClearColor& background);
    [[nodiscard]] std::string_view adapter_name() const noexcept { return device_->adapter().name; }

private:
    friend core::Result<Renderer> create_renderer(core::Logger& logger, const platform::NativeHandle& window,
                                                  platform::Size framebuffer);

    Renderer(render::rhi::Instance instance, std::unique_ptr<render::rhi::Device> device,
             render::rhi::Swapchain swapchain, TrianglePass triangle, ImGuiPass imgui);
};

// Needs a current ImGui context. `framebuffer`: pixels.
[[nodiscard]] core::Result<Renderer> create_renderer(core::Logger& logger, const platform::NativeHandle& window,
                                                     platform::Size framebuffer);

} // namespace bytee::samples
