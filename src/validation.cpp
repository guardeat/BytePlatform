#include <bytee/platform/detail/validation.hpp>

namespace bytee::platform::detail {

Result<void> validate(const PlatformDesc& desc) {
    if (desc.event_capacity == 0 || desc.event_capacity > PlatformDesc::k_max_event_capacity) {
        return make_error(ErrorCode::InvalidArgument, "event capacity {} is not in [1, {}]", desc.event_capacity,
                          PlatformDesc::k_max_event_capacity);
    }
    return {};
}

Result<void> validate(const WindowDesc& desc) {
    const auto possible = [](std::uint32_t length) { return length >= 1 && length <= WindowDesc::k_max_size; };
    if (!possible(desc.size.width) || !possible(desc.size.height)) {
        return make_error(ErrorCode::InvalidArgument, "window '{}': size {} x {} is not in [1, {}]", desc.title,
                          desc.size.width, desc.size.height, WindowDesc::k_max_size);
    }
    return {};
}

} // namespace bytee::platform::detail
