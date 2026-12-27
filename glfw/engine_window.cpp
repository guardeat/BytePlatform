// The engine functions of a window on GLFW, and the callbacks through which GLFW tells what happens to the window
// itself.

#include "engine.hpp"
#include "native.hpp"
#include "platform_impl.hpp"

#include <format>
#include <string>

namespace bytee::platform::detail {

namespace {

Size window_size(GLFWwindow* window) noexcept {
    int width = 0;
    int height = 0;
    glfwGetWindowSize(window, &width, &height);
    return to_size(width, height);
}

Size framebuffer_size(GLFWwindow* window) noexcept {
    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    return to_size(width, height);
}

float content_scale(GLFWwindow* window) noexcept {
    float x = 1.0f; // y is the same on every system
    glfwGetWindowContentScale(window, &x, nullptr);
    return x;
}

// GLFW reports the two sizes one after the other; reading both each time makes one event of them.
void on_size(GLFWwindow* window, int, int) {
    report_current_size(impl_of(window));
}

void on_content_scale(GLFWwindow* window, float scale, float) {
    WindowImpl& impl = impl_of(window);
    update_native_scale(impl.native, scale);
    impl.core.report_scale(scale);
}

void on_focus(GLFWwindow* window, int focused) {
    WindowImpl& impl = impl_of(window);
    if (impl.core.fullscreen) {
        update_covering(window, focused == GLFW_TRUE);
    }
    impl.core.report_focused(focused == GLFW_TRUE);
}

void on_iconify(GLFWwindow* window, int iconified) {
    impl_of(window).core.report_minimized(iconified == GLFW_TRUE);
}

void on_close(GLFWwindow* window) {
    impl_of(window).core.report_close_request();
}

void set_window_callbacks(GLFWwindow* window) noexcept {
    glfwSetWindowSizeCallback(window, on_size);
    glfwSetFramebufferSizeCallback(window, on_size);
    glfwSetWindowContentScaleCallback(window, on_content_scale);
    glfwSetWindowFocusCallback(window, on_focus);
    glfwSetWindowIconifyCallback(window, on_iconify);
    glfwSetWindowCloseCallback(window, on_close);
}

NativeHandle describe(GLFWwindow* window) {
    return glfwGetPlatform() == GLFW_PLATFORM_NULL ? NativeHandle{HeadlessHandle{}} : attach_native(window);
}

} // namespace

WindowImpl::WindowImpl(PlatformImpl& platform, WindowId id, GlfwWindow window)
    : handle(std::move(window))
    , native(describe(handle.get()))
    , cursors(platform.cursors)
    , core(platform.core, id,
           {.size = window_size(handle.get()),
            .framebuffer = framebuffer_size(handle.get()),
            .scale = content_scale(handle.get())}) {
    glfwSetWindowUserPointer(handle.get(), this);
    set_window_callbacks(handle.get());
    set_input_callbacks(handle.get());
    // Some systems give the focus while the window is created, before there was a callback to tell.
    core.report_focused(glfwGetWindowAttrib(handle.get(), GLFW_FOCUSED) == GLFW_TRUE);
}

void report_current_size(WindowImpl& impl) noexcept {
    impl.core.report_size(window_size(impl.handle.get()), framebuffer_size(impl.handle.get()));
}

namespace engine {

Result<std::unique_ptr<WindowImpl>> create_window(PlatformImpl& impl, WindowId id, const WindowDesc& desc) {
    glfwDefaultWindowHints();
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API); // no OpenGL context: renderers bring their own
    glfwWindowHint(GLFW_RESIZABLE, desc.resizable ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_VISIBLE, desc.visible ? GLFW_TRUE : GLFW_FALSE);
    const std::string title{desc.title}; // null-terminated
    GlfwWindow window{glfwCreateWindow(static_cast<int>(desc.size.width), static_cast<int>(desc.size.height),
                                       title.c_str(), nullptr, nullptr)};
    if (window == nullptr) {
        return std::unexpected{glfw_error(std::format("window '{}' could not be opened", desc.title))};
    }
    return std::make_unique<WindowImpl>(impl, id, std::move(window));
}

void set_title(WindowImpl& impl, std::string_view title) {
    glfwSetWindowTitle(impl.handle.get(), std::string{title}.c_str());
}

void set_visible(WindowImpl& impl, bool visible) {
    if (visible) {
        glfwShowWindow(impl.handle.get());
    } else {
        glfwHideWindow(impl.handle.get());
    }
}

void set_cursor_captured(WindowImpl& impl, bool captured) {
    glfwSetInputMode(impl.handle.get(), GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    if (glfwRawMouseMotionSupported() == GLFW_TRUE) { // motion without the system's acceleration
        glfwSetInputMode(impl.handle.get(), GLFW_RAW_MOUSE_MOTION, captured ? GLFW_TRUE : GLFW_FALSE);
    }
    // Changing the mode may put the cursor elsewhere, which is no motion: it goes on from here.
    double x = 0.0;
    double y = 0.0;
    glfwGetCursorPos(impl.handle.get(), &x, &y);
    impl.cursor.place(x, y);
}

void set_cursor_shape(WindowImpl& impl, CursorShape shape) {
    glfwSetCursor(impl.handle.get(), impl.cursors.get(shape));
}

NativeHandle native_handle(const WindowImpl& impl) noexcept {
    return impl.native;
}

} // namespace engine

} // namespace bytee::platform::detail
