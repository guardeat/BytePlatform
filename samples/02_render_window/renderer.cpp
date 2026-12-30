#include "renderer.hpp"

#include "to_native_window.hpp"

#include <cstdint>
#include <utility>

namespace bytee::samples {

namespace {

constexpr std::uint32_t k_frames_in_flight = 2;

core::Extent2D to_extent(platform::Size size) noexcept {
    return {.width = size.width, .height = size.height};
}

} // namespace

core::Result<Renderer> create_renderer(core::Logger& logger, const platform::NativeHandle& window,
                                       platform::Size framebuffer) {
    const gpu::InstanceFactory factory{logger};
    core::Result<gpu::Instance> instance =
        factory.create_instance({.app_name = "02_render_window", .enable_validation = true});
    if (!instance) {
        return std::move(instance).error();
    }
    core::Result<gpu::Device> created = instance->create_device({.debug_name = "Device"});
    if (!created) {
        return std::move(created).error();
    }
    auto device = std::make_unique<gpu::Device>(std::move(*created));
    core::Result<gpu::Swapchain> swapchain = device->create_swapchain(
        {.window = to_native_window(window), .extent = to_extent(framebuffer), .frames_in_flight = k_frames_in_flight});
    if (!swapchain) {
        return std::move(swapchain).error();
    }
    core::Result<TrianglePass> triangle = create_triangle_pass(*device, swapchain->format());
    if (!triangle) {
        return std::move(triangle).error();
    }
    core::Result<ImGuiPass> imgui = create_imgui_pass(*device, swapchain->format(), k_frames_in_flight);
    if (!imgui) {
        return std::move(imgui).error();
    }
    return Renderer{std::move(*instance), std::move(device), std::move(*swapchain), std::move(*triangle),
                    std::move(*imgui)};
}

Renderer::Renderer(gpu::Instance instance, std::unique_ptr<gpu::Device> device, gpu::Swapchain swapchain,
                   TrianglePass triangle, ImGuiPass imgui)
    : instance_(std::move(instance))
    , device_(std::move(device))
    , swapchain_(std::move(swapchain))
    , graph_(*device_)
    , triangle_(std::move(triangle))
    , imgui_(std::move(imgui)) {}

Renderer::~Renderer() {
    if (device_ != nullptr) {
        static_cast<void>(device_->wait_idle()); // the last frames may still be drawn; if this fails, they are not
    }
}

core::Result<bool> Renderer::draw(platform::Size framebuffer, const gpu::ClearColor& background) {
    swapchain_.resize(to_extent(framebuffer)); // does nothing unless the size changed
    core::Result<gpu::SwapchainFrame> frame = swapchain_.acquire();
    if (!frame) {
        return std::move(frame).error();
    }
    if (!frame->is_valid()) {
        return false;
    }
    graph_.reset();
    const gpu::graph::TextureRef backbuffer = graph_.import_texture(
        "backbuffer", frame->texture, {.before = gpu::ResourceState::Undefined, .after = gpu::ResourceState::Present});
    triangle_.set_target(backbuffer);
    triangle_.set_clear_color(background);
    graph_.add_pass("Triangle", triangle_);
    imgui_.set_target(backbuffer);
    graph_.add_pass("ImGui", imgui_);
    core::Result<gpu::CommandList> commands = graph_.record();
    if (!commands) {
        return std::move(commands).error();
    }
    if (core::Result<gpu::SyncPoint> presented = device_->present(swapchain_, std::move(*commands)); !presented) {
        return std::move(presented).error();
    }
    return true;
}

} // namespace bytee::samples
