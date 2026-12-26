# BytePlatform

Windows, events and input for the ByteEngine family in C++23 (namespace `bytee::platform`): keyboard, mouse, text and
gamepads as plain data, independent of any renderer or game. The implementation is chosen at build time: a program
links `bytee::platform_glfw` (GLFW) or `bytee::platform_scripted` (for tests, which script what happens). The API
depends only on [ByteMath](https://github.com/guardeat/ByteMath).

**Status:** the first version is complete (docs/roadmap.md): windows, fullscreen, monitors, keyboard, mouse, text,
gamepads and a frame clock on GLFW. Tested on macOS and, headless, on Linux; the Windows code has not been built yet.

## Usage
```cmake
add_subdirectory(BytePlatform)
target_link_libraries(game PRIVATE bytee::platform_glfw) # tests link bytee::platform_scripted instead
```
```cpp
#include <bytee/platform/bytee_platform.hpp>

#include <cstdio>

namespace platform = bytee::platform;

int main() {
    platform::Result<platform::Platform> platform = platform::Platform::create();
    if (!platform) {
        std::fprintf(stderr, "%s\n", platform.error().message.c_str());
        return 1;
    }
    platform::Result<platform::Window> window = platform->create_window({.title = "Game"});
    if (!window) {
        std::fprintf(stderr, "%s\n", window.error().message.c_str());
        return 1;
    }
    platform::Input input;
    platform::FrameClock clock;
    float x = 0.0f;
    while (!window->should_close()) {
        platform->poll();
        input.update(platform->events());
        const float seconds = clock.tick();
        if (input.keyboard.down(platform::Key::D)) {
            x += 5.0f * seconds;
        }
        if (input.keyboard.pressed(platform::Key::Escape)) {
            window->request_close();
        }
        // draw the player at x: a renderer needs window->native_handle() and window->framebuffer_size()
    }
}
```
In a test, nothing happens but what the test says:
```cpp
#include <bytee/platform/scripted.hpp>

platform::scripted::push_event(platform, platform::KeyPressed{.window = window.id(), .key = platform::Key::D});
platform::scripted::resize(window, {.width = 800, .height = 600});
platform.poll(); // events() lists both
```

## Build and test
```sh
cmake --preset debug && cmake --build --preset debug && ctest --preset debug      # presets: debug release asan tsan
./build/debug/bin/01_input_viewer      # prints what you type, click and do to the window
./build/debug/bin/02_render_window     # ByteRender and Dear ImGui in a BytePlatform window
```
The second sample fetches [ByteRender](https://github.com/guardeat/ByteRender) and needs `glslangValidator` to build and
Vulkan to run; `-DBYTEE_PLATFORM_BUILD_RENDER_SAMPLE=OFF` leaves it out.

Requirements: CMake 3.25+ and a C++23 compiler with `std::expected` (Apple Clang 16+, Clang 17+, GCC 13+, MSVC 2022
17.6+). ByteMath is fetched, or taken from a `ByteMath` directory next to BytePlatform; GLFW is fetched. On Linux it
needs the X11 and Wayland development packages (Debian / Ubuntu):
```sh
sudo apt install pkgconf libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev \
  libwayland-dev libwayland-bin libxkbcommon-dev wayland-protocols
```

- Rules: [`CLAUDE.md`](CLAUDE.md)
- Design: [`docs/architecture.md`](docs/architecture.md)
- Plan: [`docs/roadmap.md`](docs/roadmap.md)

## License
MIT — see [LICENSE](LICENSE).
