# BytePlatform

Windows, events and input for the ByteEngine family in C++23 (namespace `bytee::platform`): keyboard, mouse, text and
gamepads as plain data, independent of any renderer or game. The implementation is chosen at build time: a program
links `bytee::platform_glfw` (GLFW) or `bytee::platform_scripted` (for tests, which script what happens). The API
depends only on [ByteMath](https://github.com/guardeat/ByteMath).

**Status:** in development; windows, keyboard, mouse, text and gamepads work (GLFW), as do fullscreen, monitors
and the frame clock; the rendering sample follows (see the plan).

## Build and test
```sh
cmake --preset debug && cmake --build --preset debug && ctest --preset debug      # presets: debug release asan tsan
./build/debug/bin/01_input_viewer      # prints what you type, click and do to the window
```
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
