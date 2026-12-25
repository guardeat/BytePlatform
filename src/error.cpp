#include <bytee/platform/error.hpp>

namespace bytee::platform {

std::string_view to_string(ErrorCode code) noexcept {
    switch (code) {
    case ErrorCode::InvalidArgument: return "invalid argument";
    case ErrorCode::AlreadyExists: return "already exists";
    case ErrorCode::Unavailable: return "unavailable";
    case ErrorCode::SystemFailure: return "system failure";
    }
    return "unknown error";
}

} // namespace bytee::platform
