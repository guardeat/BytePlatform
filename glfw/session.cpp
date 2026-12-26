#include "session.hpp"

#include "glfw.hpp"

#include <atomic>

namespace bytee::platform::detail {

namespace {

// GLFW is one per process, so one session is too. The library's only global state.
std::atomic<bool> session_alive{false};

} // namespace

Error glfw_error(std::string_view what) {
    const char* text = nullptr;
    const int code = glfwGetError(&text);
    return Error{.code = code == GLFW_PLATFORM_UNAVAILABLE ? ErrorCode::Unavailable : ErrorCode::SystemFailure,
                 .message = std::format("{}: {}", what, text != nullptr ? text : "GLFW gave no reason")};
}

Result<GlfwSession> GlfwSession::open(bool headless) {
    if (session_alive.exchange(true, std::memory_order_acq_rel)) {
        return make_error(ErrorCode::AlreadyExists,
                          "only one platform may be alive at a time (GLFW is one per process)");
    }
    // Hints outlive glfwTerminate: all that matter are set every time.
    glfwInitHint(GLFW_PLATFORM, headless ? GLFW_PLATFORM_NULL : GLFW_ANY_PLATFORM);
    glfwInitHint(GLFW_COCOA_CHDIR_RESOURCES, GLFW_FALSE); // the working directory is the program's business
    if (glfwInit() != GLFW_TRUE) {
        Error error = glfw_error("GLFW could not be initialized");
        session_alive.store(false, std::memory_order_release);
        return std::unexpected{std::move(error)};
    }
    return GlfwSession{};
}

GlfwSession::~GlfwSession() {
    if (active_) {
        glfwTerminate();
        session_alive.store(false, std::memory_order_release);
    }
}

} // namespace bytee::platform::detail
