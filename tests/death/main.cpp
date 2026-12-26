// Runs the death test case named by the first argument. A case that returns did not abort: exit code 1, which
// expect_abort.cmake reports as a failure.

#include "cases.hpp"

#include <array>
#include <cstdio>
#include <string_view>

namespace {

struct DeathCase {
    std::string_view name;
    void (*run)();
};

namespace death = bytee::tests::death;

constexpr std::array k_cases{
    DeathCase{"assert_failure", death::assert_failure},
    DeathCase{"dead_zone_radius", death::dead_zone_radius},
    DeathCase{"frame_clock_limit", death::frame_clock_limit},
    DeathCase{"platform_before_window", death::platform_before_window},
    DeathCase{"poll_on_another_thread", death::poll_on_another_thread},
    DeathCase{"window_on_another_thread", death::window_on_another_thread},
    DeathCase{"moved_from_window", death::moved_from_window},
    DeathCase{"negative_wait", death::negative_wait},
    DeathCase{"push_window_change", death::push_window_change},
};

} // namespace

int main(int argc, char** argv) {
    const std::string_view name = argc == 2 ? std::string_view{argv[1]} : std::string_view{};
    for (const DeathCase& death_case : k_cases) {
        if (death_case.name == name) {
            death_case.run();
            return 1;
        }
    }
    std::fprintf(stderr, "usage: bytee_platform_death_tests <case>; unknown case '%.*s'\n",
                 static_cast<int>(name.size()), name.data());
    return 2;
}
