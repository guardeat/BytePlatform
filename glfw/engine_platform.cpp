// The engine functions of a platform on GLFW.

#include "engine.hpp"
#include "platform_impl.hpp"

namespace bytee::platform::detail::engine {

Result<std::unique_ptr<PlatformImpl>> create_platform(const PlatformDesc& desc) {
    return GlfwSession::open(desc.headless).transform([&desc](GlfwSession session) {
        return std::make_unique<PlatformImpl>(std::move(session), desc);
    });
}

void poll(PlatformImpl&) {
    glfwPollEvents();
}

void wait(PlatformImpl&, std::optional<float> seconds) {
    if (seconds) {
        glfwWaitEventsTimeout(static_cast<double>(*seconds));
    } else {
        glfwWaitEvents();
    }
}

void wake(PlatformImpl&) noexcept {
    glfwPostEmptyEvent();
}

} // namespace bytee::platform::detail::engine
