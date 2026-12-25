#pragma once

// Errors for operations that can fail in a correct program (no display, a refused window). Programmer errors assert
// instead (config.hpp).
//
//   Result<Window> Platform::create_window(const WindowDesc& desc) {
//       if (desc.size.width == 0) return make_error(ErrorCode::InvalidArgument, "window '{}' has no width",
//       desc.title);
//       ...
//   }

#include <expected>
#include <format>
#include <string>
#include <string_view>
#include <utility>

namespace bytee::platform {

enum class ErrorCode {
    InvalidArgument, // an impossible description (a window without a size)
    AlreadyExists,   // a second platform while one is alive
    Unavailable,     // the system has no display to open windows on
    SystemFailure,   // the operating system refused; the message carries its text
};

[[nodiscard]] std::string_view to_string(ErrorCode code) noexcept;

struct Error {
    ErrorCode code = ErrorCode::InvalidArgument;
    std::string message;
};

template <class Value_>
using Result = std::expected<Value_, Error>;

// Creates an error with a formatted message: `return make_error(ErrorCode::InvalidArgument, "width {}", width);`
template <class... Args_>
[[nodiscard]] std::unexpected<Error> make_error(ErrorCode code, std::format_string<Args_...> format, Args_&&... args) {
    return std::unexpected<Error>{Error{code, std::format(format, std::forward<Args_>(args)...)}};
}

} // namespace bytee::platform
