#include "renderer.hpp"

#include <cstdint>
#include <utility>
#include <variant>

namespace bytee::samples {

namespace rhi = render::rhi;

namespace {

constexpr std::uint32_t k_frames_in_flight = 2;

core::Extent2D to_extent(platform::Size size) noexcept {
    return {.width = size.width, .height = size.height};
}

struct ToNativeWindow {
    using Platform = rhi::NativeWindow::Platform;

    rhi::NativeWindow operator()(const platform::MetalHandle& metal) const noexcept {
        return {.platform = Platform::Metal, .handle = metal.layer};
    }
    rhi::NativeWindow operator()(const platform::Win32Handle& win32) const noexcept {
        return {.platform = Platform::Win32, .display = win32.instance, .handle = win32.window};
    }
    rhi::NativeWindow operator()(const platform::XlibHandle& xlib) const noexcept {
        return {.platform = Platform::Xlib, .display = xlib.display, .id = xlib.window};
    }
    rhi::NativeWindow operator()(const platform::WaylandHandle& wayland) const noexcept {
        return {.platform = Platform::Wayland, .display = wayland.display, .handle = wayland.surface};
    }
    rhi::NativeWindow operator()(const platform::HeadlessHandle&) const noexcept { return {}; }
};

} // namespace

rhi::NativeWindow to_native_window(const platform::NativeHandle& handle) noexcept {
    return std::visit(ToNativeWindow{}, handle);
}

core::Result<Renderer> create_renderer(core::Logger& logger, const platform::NativeHandle& window,
                                       platform::Size framebuffer) {
    const rhi::InstanceFactory factory{logger};
    core::Result<rhi::Instance> instance =
        factory.create_instance({.app_name = "02_render_window", .enable_validation = true});
    if (!instance) {
        return std::move(instance).error();
    }
    core::Result<rhi::Device> created = instance->create_device({.debug_name = "Device"});
    if (!created) {
        return std::move(created).error();
    }
    auto device = std::make_unique<rhi::Device>(std::move(*created));
    core::Result<rhi::Swapchain> swapchain = device->create_swapchain(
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

Renderer::Renderer(rhi::Instance instance, std::unique_ptr<rhi::Device> device, rhi::Swapchain swapchain,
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

core::Result<bool> Renderer::draw(platform::Size framebuffer, const rhi::ClearColor& background) {
    swapchain_.resize(to_extent(framebuffer)); // does nothing unless the size changed
    core::Result<rhi::SwapchainFrame> frame = swapchain_.acquire();
    if (!frame) {
        return std::move(frame).error();
    }
    if (!frame->is_valid()) {
        return false;
    }
    graph_.reset();
    const render::TextureRef backbuffer = graph_.import_texture(
        "backbuffer", frame->texture, {.before = rhi::ResourceState::Undefined, .after = rhi::ResourceState::Present});
    triangle_.set_target(backbuffer);
    triangle_.set_clear_color(background);
    graph_.add_pass("Triangle", triangle_);
    imgui_.set_target(backbuffer);
    graph_.add_pass("ImGui", imgui_);
    core::Result<rhi::CommandList> commands = graph_.record();
    if (!commands) {
        return std::move(commands).error();
    }
    if (core::Result<rhi::SyncPoint> presented = device_->present(swapchain_, std::move(*commands)); !presented) {
        return std::move(presented).error();
    }
    return true;
}

} // namespace bytee::samples
