#pragma once

#include <bytee/platform/event.hpp>

#include <string>

namespace bytee::samples {

// One line that describes `event`.
[[nodiscard]] std::string to_text(const platform::Event& event);

} // namespace bytee::samples
