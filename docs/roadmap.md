# BytePlatform — Roadmap

One step per prompt. Each step: plan → implement → from-scratch build of every preset, tests (zero noise) → one commit.

- [x] **Step 0 — Rules & design.** `CLAUDE.md`, `docs/architecture.md`, `docs/roadmap.md`. Decisions: GLFW first, hidden
  behind an implementation chosen at build time (no virtual dispatch); `Input` is a plain value made from events and
  knows neither windows nor the platform; `Window` is a move-only object; no logger; ByteMath is the only dependency.
- [x] **Step 1 — Build system.** CMake (static library `bytee::platform`), presets (debug / release / asan / tsan),
  warnings as errors, LTO, sanitizers, `format` / `format_check`, doctest and death-test harnesses, `config.hpp` with
  `BYTEE_PLATFORM_ASSERT`, `error.hpp` (`Result`, `make_error`), ByteMath from the sibling directory or fetched, CI.
- [x] **Step 2 — Events and input.** `ids.hpp`, `key.hpp`, `event.hpp`, `input.hpp`: keyboard, mouse and gamepad state
  from events; presses within one frame, lost focus, lost events. Tests without any OS.
- [x] **Step 3 — Platform, Window and the scripted implementation.** `platform.hpp`, `window.hpp`, the front-end
  (`front/`), the bounded event queue and `bytee::platform_scripted`. Contract tests, death tests, zero-allocation tests.
- [x] **Step 4 — GLFW windows.** `bytee::platform_glfw` (GLFW fetched, pinned): windows, window events, HiDPI, native
  handles on macOS / Windows / Linux, headless mode. The contract tests run on it.
- [x] **Step 5 — GLFW keyboard, mouse and text.** Keys, buttons, motion, scrolling, text, cursor capture with raw motion.
  Sample `01_input_viewer` (prints events).
- [x] **Step 6 — Gamepads.** Connecting and disconnecting, buttons, sticks, triggers, dead zones.
- [x] **Step 7 — Frame clock, fullscreen, monitors.** `FrameClock`; borderless fullscreen; the monitor list.
- [x] **Step 8 — Rendering sample and docs.** `02_render_window`: ByteRender in a BytePlatform window with Dear ImGui fed
  from our events; README with usage.

## Adoption (in ByteAnimation, after Step 8)
- Its samples use BytePlatform instead of the window helpers compiled from ByteRender's `samples/common`.

## Later
- An event for the cursor leaving a window (a UI keeps its last widget highlighted), the shape of the cursor and the
  clipboard: what feeding Dear ImGui in Step 8 found missing.
- Action mapping (named actions bound to keys and buttons), as a separate module — once two games need the same code
- Recording and replaying events
- Cursor shapes, window icons, clipboard, dropped files
- Gamepad rumble and an IME composition API (GLFW has neither: another implementation, e.g. SDL3)
- Packaging: `install()` + `find_package(BytePlatform)`

## Open decisions
- (none)
