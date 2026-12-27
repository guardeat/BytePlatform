// The engine functions of a platform on GLFW.

#include "engine.hpp"
#include "platform_impl.hpp"

namespace bytee::platform::detail::engine {

Result<std::unique_ptr<PlatformImpl>> create_platform(const PlatformDesc& desc) {
    return GlfwSession::open(desc.headless).transform([&desc](GlfwSession session) {
        return std::make_unique<PlatformImpl>(std::move(session), desc);
    });
}

void poll(PlatformImpl& impl) {
    glfwPollEvents();
    impl.gamepads.poll(impl.core);
}

void wait(PlatformImpl& impl, std::optional<float> seconds) {
    if (seconds) {
        glfwWaitEventsTimeout(static_cast<double>(*seconds));
    } else {
        glfwWaitEvents();
    }
    impl.gamepads.poll(impl.core);
}

std::optional<std::string> clipboard_text(PlatformImpl&) {
    const char* text = glfwGetClipboardString(nullptr);
    return text == nullptr ? std::nullopt : std::optional<std::string>{text};
}

void set_clipboard_text(PlatformImpl&, std::string_view text) {
    glfwSetClipboardString(nullptr, std::string{text}.c_str());
}

void wake(PlatformImpl&) noexcept {
    glfwPostEmptyEvent();
}

} // namespace bytee::platform::detail::engine
