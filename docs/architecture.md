# BytePlatform — Architecture

## 1. Goals
- **One way to open a window and read input** for the ByteEngine family: games, tools and samples stop carrying their
  own window helpers.
- **Generic.** It knows no renderer, no game and no engine. A window hands out a native handle; what "jump" means is
  the game's business.
- **Input is data.** Events are plain values, and `Input` is computed from them alone. Where they come from — the OS, a
  test, a recording — makes no difference.
- **Independent of the library behind it, chosen at build time.** GLFW first; replacing it changes no user code.
- **Easy to use correctly.** Held and pressed are separate questions, keys do not stick when the window loses focus,
  and a full event queue cannot leave a key down.

Non-goals: rendering, OpenGL contexts, audio, files, UI widgets, the game loop, and (in v1) action mapping, gamepad
rumble and mobile.

## 2. Modules and layout
```
bytee::math (ByteMath)
   ↑
bytee::platform           the API: events, input, descriptions, errors (no OS)
   ↑
bytee::platform_glfw      the API implemented with GLFW (GLFW private)        ─┐ a program links exactly one
bytee::platform_scripted  what happens is scripted by a test                  ─┘
```
```
include/bytee/platform/
  bytee_platform.hpp  umbrella header
  config.hpp          BYTEE_PLATFORM_ASSERT and build switches
  error.hpp           ErrorCode, Error, Result<T>, make_error
  ids.hpp             WindowId, GamepadId, MonitorId
  key.hpp             Key, MouseButton, GamepadButton, GamepadStick, GamepadTrigger
  size.hpp            Size
  cursor_shape.hpp    CursorShape
  monitor.hpp         Monitor
  event.hpp           the event structs, Event (std::variant)
  keyboard.hpp        Keyboard
  mouse.hpp           Mouse
  gamepad.hpp         Gamepad, Gamepads, apply_dead_zone
  input.hpp           Input: the three above, updated from events
  native_handle.hpp   NativeHandle (std::variant)
  window.hpp          WindowDesc, Window
  platform.hpp        PlatformDesc, Platform
  frame_clock.hpp     FrameClock
  detail/             internals: ButtonStates (what down / pressed / released mean), EventQueue, PlatformCore and
                      WindowCore (what implementations share), validation, ImplAccess
src/                  OS-independent code: input, errors
front/                every Platform and Window function, written once, compiled into each implementation;
                      engine.hpp, the functions an implementation supplies
glfw/                 bytee::platform_glfw: the engine functions on GLFW, private headers
scripted/             bytee::platform_scripted: the engine functions; include/bytee/platform/scripted.hpp
samples/              01_input_viewer; 02_render_window (ByteRender); for other projects' samples too: imgui/
                      (Dear ImGui fed from events), byterender/ (a window as ByteRender wants it)
tests/                doctest tests (contract tests run against each implementation), death tests, allocation tests
```

The parts depend on each other in one direction, and `Input` is not connected to `Platform` at all:
```
Platform ──creates──▶ Window
   │
   └──poll()──▶ Event list ──▶ Input
```

## 3. Conventions
| | |
|---|---|
| Window size, cursor | *points*, `float` for the cursor; origin top left, **Y down** |
| Framebuffer size | *pixels*; `content_scale` = the OS's UI scale. On macOS and Wayland pixels = points × scale; on Windows and X11 points are pixels |
| Mouse motion | right and down are positive |
| Scrolling | right and up are positive; wheel notches (fractions on trackpads) |
| Sticks | [-1, 1], right and **up** are positive (GLFW reports down as positive: converted) |
| Triggers | [0, 1], 0 is released (GLFW reports [-1, 1]: converted) |
| Time | seconds, `float` |

## 4. Build-time implementation
The same scheme as BytePhysics. `Platform` and `Window` are declared once and hold their implementation behind a
pointer to an incomplete type (`detail::PlatformImpl`, `detail::WindowImpl`), which the implementation library
defines. Every member function is written once, in the **front-end** (`front/*.cpp`): validation, asserts, ids, the event
queue. It calls the **engine functions** (`front/engine.hpp`) that each implementation supplies. Libraries link
`bytee::platform`; the **executable** links one implementation. Linking none or two is a link error, never a run-time
surprise.

What implementations share is `detail::PlatformCore` (the event queue, the thread, window ids) and `detail::WindowCore`
(a window's state). **A window's state and its events change together**: implementations call `report_size`,
`report_focused`, ... which update what `size()`, `is_focused()`, ... return and queue the event, or do nothing when
nothing changed. A window's first size and scale make no events; getting the focus
always is one, also when the window opens with it.

## 5. Platform
```cpp
platform::Result<platform::Platform> platform = platform::Platform::create();
if (!platform) {
    std::fprintf(stderr, "%s\n", platform.error().message.c_str());
    return 1;
}
platform::Result<platform::Window> window = platform->create_window({.title = "Game", .size = {1280, 800}});
if (!window) {
    std::fprintf(stderr, "%s\n", window.error().message.c_str());
    return 1;
}

platform::Input input;
platform::FrameClock clock;
while (!window->should_close()) {
    platform->poll();
    input.update(platform->events());
    const float seconds = clock.tick();

    if (input.keyboard.pressed(platform::Key::Escape)) {
        window->request_close();
    }
    // simulate, animate, draw
}
```
- `PlatformDesc`: `event_capacity` (events kept per poll, default 1024), `headless` (no display needed: servers, CI).
- `Platform` is move-only. Its implementation lives on the heap, so moving it leaves windows intact.
- `poll()` replaces the event list with what happened since the last poll and returns at once. `wait()` and
  `wait_for(seconds)` do the same but sleep until something happens (a minimized game, a tool). `wake()` ends a wait
  from any thread.
- `events()` is a span, in the order things happened, valid until the next poll or wait. What happens in between
  (windows opened or closed while the program reads the events) waits in a second list for the next poll.
- `wait()` returns at once when something is already waiting there.
- **A full queue.** Beyond the capacity, events are dropped, and the list ends with one `EventsLost` event (its slot is
  reserved) carrying the count. `Input` then releases everything, because a lost release would otherwise leave a key
  down for good.

## 6. Window
- Created by `Platform::create_window(const WindowDesc&)`: title, size in points, resizable, visible (`set_visible`
  shows it later).
- **Move-only; its destructor closes the OS window.** It must be destroyed before its platform (asserted). Events of a
  closed window that are already in the list keep its id; ids are never reused. Destroying a focused window reports
  `WindowUnfocused` with the next poll, so keys held at that moment do not stay down.
- Closing: the close button makes `should_close()` true and produces `WindowCloseRequested`. The window stays until its
  owner destroys it; `cancel_close()` refuses ("save first?"), `request_close()` asks from code,
  with the same event.
- `size()` (points), `framebuffer_size()` (pixels; zero while minimized on some systems), `content_scale()`,
  `is_focused()`, `is_minimized()`, `set_title()`, `id()`.
- `set_cursor_captured(bool)` hides the cursor and removes its limits, with raw motion where the system has it. This is
  a property of the window, not of the input. Changing it never produces a jump in the mouse motion.
- **Fullscreen** is borderless: `enter_fullscreen(monitor)` covers a monitor (none given: the one the window is on) in
  the resolution it has, `leave_fullscreen()` goes back to the size and place before, `is_fullscreen()` tells. It
  returns `Unavailable` for a monitor that is not connected. A hidden window is shown by it, and hiding a fullscreen
  window ends it. The new size comes as `WindowResized`, like any other. If the monitor is unplugged, the system moves
  the window; leaving still brings the old size back.
- `set_cursor_shape(shape)` picks one of the system's cursors (`CursorShape`); the arrow stands in for one it lacks.
- `native_handle()` returns what a renderer presents to, without window-system types:
  ```cpp
  struct MetalHandle { void* layer; };                      // CAMetalLayer*
  struct Win32Handle { void* instance; void* window; };     // HINSTANCE, HWND
  struct XlibHandle { void* display; std::uint64_t window; }; // Display*, Window
  struct WaylandHandle { void* display; void* surface; };   // wl_display*, wl_surface*
  struct HeadlessHandle {};                                 // nothing to present to
  using NativeHandle = std::variant<MetalHandle, Win32Handle, XlibHandle, WaylandHandle, HeadlessHandle>;
  ```
  ByteRender's `rhi::NativeWindow` has the same cases; the application converts with one `std::visit`, so neither
  library knows the other. On macOS the window owns the layer and keeps its `contentsScale` right.

**Clipboard.** `Platform::clipboard_text()` (none: it holds no text) and `set_clipboard_text()`. Headless and scripted
platforms have one of their own and leave the system's alone.

**Monitors.** `Platform::monitors()` lists the connected ones as values, the primary one first: `MonitorId`, name, size in
points, scale, refresh rate. A monitor keeps its id while it is connected and gets a new one when plugged in again. There
is no event for it: a settings menu lists them when it opens.

## 7. Events
`Event` is a `std::variant` of small trivially copyable structs; window, keyboard, mouse and text events carry their
`WindowId`.

| Kind | Events |
|---|---|
| Window | `WindowCloseRequested`, `WindowResized` (points and pixels), `WindowScaleChanged`, `WindowFocused`, `WindowUnfocused`, `WindowMinimized`, `WindowRestored` |
| Keyboard | `KeyPressed` (with `repeat`), `KeyReleased`, `TextEntered` (one `char32_t`) |
| Mouse | `MouseMoved` (position and motion), `MouseLeft` (the window), `MouseButtonPressed`, `MouseButtonReleased`, `MouseScrolled` |
| Gamepad | `GamepadConnected`, `GamepadDisconnected`, `GamepadButtonPressed`, `GamepadButtonReleased`, `GamepadStickMoved`, `GamepadTriggerMoved` |
| Queue | `EventsLost` (how many) |

- **Keys are places, text is characters.** `Key::W` is the key right of Q's place on a US keyboard, whatever is printed
  on it, so WASD works on every layout. Text fields read `TextEntered`, never keys.
- `to_string` names keys, buttons, sticks and triggers for logs and settings (the enumerator's name).
- Keys we have no name for: `key` is `std::optional<Key>`, empty for them, next to the system's `scancode`.
- `TextEntered` carries one code point, so events own no memory. Longer text is several events.

## 8. Input
```cpp
if (input.keyboard.down(platform::Key::W)) { /* walk */ }
if (input.keyboard.pressed(platform::Key::Space)) { /* jump */ }
const math::Vec2 look = input.mouse.motion();          // this frame's motion, all of it
for (const platform::Gamepad& pad : input.gamepads) {
    const math::Vec2 move = platform::apply_dead_zone(pad.stick(platform::GamepadStick::Left), 0.15f);
}
```
- A plain value: default-constructible, copyable, no allocation. A copy can go to another thread or be kept for a replay.
- `update(events)` = `begin_frame()` (forget last frame's presses, motion and scrolling) + `apply(event)` for each.
  Calling the two directly filters events without copying them:
  ```cpp
  input.begin_frame();
  for (const platform::Event& event : platform->events()) {
      if (!ui.consumes(event)) {
          input.apply(event);
      }
  }
  ```
  A filter must let releases, lost focus and `EventsLost` through; otherwise keys stay down.
- `pressed` and `released` are true for the whole frame. A key tapped within one frame is both, and not `down`: quick
  taps are never missed. Key repeats are not presses.
- **Lost focus releases** every key and mouse button, reported as `released`.
- `gamepads` holds up to 16, in the order they were connected. A disconnected one leaves it; plugged in again it has a
  new `GamepadId`. **Any event of an unknown gamepad connects it**, so an `Input` created in the middle of a game works.
- **Lost events** (`EventsLost`) release every key and mouse button and remove every gamepad (its disconnection may be
  among them); a gamepad that is still there returns with its next event.
- Stick and trigger values are raw; `apply_dead_zone` is a free function (radial, rescaled to start at 0), because
  the right size depends on the game.
- Several windows: one `Input` over all events fits games (`mouse.window()` says where the cursor is); an editor can
  keep one `Input` per window and apply only that window's events. Both work without support from `Platform`.
- **Fixed steps.** A frame may run zero or several simulation steps, so `pressed` must be read once per frame and
  remembered until a step uses it, not asked inside each step.

## 9. Frame clock
`FrameClock::tick()` returns the seconds since the last tick, at most `max_frame_seconds` (default 0.1), so a breakpoint
or a hitch does not become one huge step; the first tick returns 0. An overload takes the time point, for tests. It is
independent of `Platform`. Splitting frames into fixed steps is BytePhysics' `FixedStepper`.

## 10. GLFW implementation (`bytee::platform_glfw`)
- GLFW 3.4, fetched and pinned, built without its docs, tests, examples and install rules; windows are created with
  `GLFW_NO_API` (no OpenGL context).
- **Global state.** GLFW is initialized once per process and `glfwPollEvents` serves every window, so two platforms
  would take each other's events. Therefore **one `Platform` may be alive at a time**; a second `create()` returns
  `ErrorCode::AlreadyExists`. This is the library's only global state (ByteRender's `Instance` has the same rule for
  the same reason).
- Callbacks reach their `WindowImpl` through GLFW's window user pointer and only append to the event queue. No error
  callback is installed: failures read `glfwGetError` into the returned `Error`.
- Gamepads are read on every poll (GLFW has no callbacks for their buttons) and compared with the last poll; the
  differences become events (`GamepadSlot`). GLFW's limits: a press and release between two polls is missed, gamepads do
  not end a wait, and devices it does not know as gamepads (flight sticks, wheels) are left out.
- **Mouse motion** is the difference of GLFW's cursor positions (`CursorTracker`). It starts anew where the cursor comes
  back into the window and where capturing or freeing it puts it, so it never jumps.
- Horizontal scrolling is negated: GLFW's is positive to the left.
- **Fullscreen** is `glfwSetWindowMonitor` with the monitor's current video mode, which changes no resolution. GLFW
  minimizes such a window when it loses the focus (its default). **Not on macOS:** GLFW lists no Retina modes and would
  switch to the nearest one it knows (seen: 1512 x 982 at scale 2 became 1920 x 1200 at scale 1). There the window
  loses its borders and covers the screen, above the menu bar and the Dock while it has the focus. The green button is
  the system's own fullscreen: only a `WindowResized` for us.
- A monitor's id is kept in its GLFW user pointer, which lives as long as the monitor is connected.
- `GLFW_COCOA_CHDIR_RESOURCES` is off: opening a window must not change the working directory.
- `headless` uses GLFW's null platform, so the real implementation runs in CI without a display: the contract tests, and
  `tests/glfw/`, which resizes, minimizes and focuses the GLFW windows behind the API and gets the real callbacks. The
  null platform has no keyboard or mouse: those tests call the installed callbacks themselves.
- **Allocation.** Neither this library nor GLFW allocates in a poll (tested headless, GLFW through its allocator hooks).
  With real windows the operating system does: measured on macOS (2026-12-26), 0 GLFW allocations and about 0.7
  `operator new` calls per poll, from the system's own libraries.
- On macOS every window gets a `CAMetalLayer` when it opens; its `contentsScale` follows the window's scale.
- **Dragging or resizing a window** blocks `glfwPollEvents` until the mouse is released on Windows and macOS. Frames
  stop meanwhile; `FrameClock` limits the step that follows. An application that renders on its own thread keeps
  drawing.

## 11. Scripted implementation (`bytee::platform_scripted`)
`<bytee/platform/scripted.hpp>` pushes input events for the next poll, does to windows what a user would (closing,
resizing, scaling, focusing, minimizing; each with its events), connects and disconnects monitors, and reports what the
program did (title, visibility, wakes). One window at a time has the focus, waiting never sleeps, and several scripted
platforms may be alive at once.
Pushed events pass through the same queue, so downstream tests exercise the real order, capacity and input rules. For
input logic alone no platform is needed: tests build an `Event` array and call `Input::update`.

## 12. Threading
- Creating the platform, polling and every window function belong to the **main thread** (macOS requires it). The
  thread that created the `Platform` is remembered and asserted.
- `wake()` may be called from any thread.
- `Event`, `Input` and sizes are values: copy them to other threads.
- With a render thread, the main thread passes the framebuffer size along with the frame's data, and the render thread
  resizes its swapchain. It never calls `Window`.

## 13. Errors
- `Result<T>` = `std::expected<T, Error>`; `Error { ErrorCode code; std::string message; }`; codes: `InvalidArgument`
  (an impossible description), `AlreadyExists` (a second live platform), `Unavailable` (no display), `SystemFailure`
  (the OS or GLFW refused; the message carries its text).
- `BYTEE_PLATFORM_ASSERT` for programmer errors: calls from another thread, a window outliving its platform, use of a
  moved-from object.

## 14. Build and testing
- CMake: `bytee::platform`, `bytee::platform_glfw`, `bytee::platform_scripted` (static libraries; the implementations link
  `bytee::platform` publicly). ByteMath from `BYTEE_PLATFORM_BYTEMATH_DIR` (default: the sibling `../ByteMath`; without
  one, a pinned commit is fetched) unless a `bytee::math` target exists; GLFW fetched unless a `glfw` target exists
  (`BYTEE_PLATFORM_BUILD_GLFW=OFF` leaves the implementation out: no GLFW, no X11 / Wayland packages).
- Presets `debug`, `release` (LTO), `asan`, `tsan`.
- Tests (doctest): input tests on event arrays; **contract tests** compiled once per implementation (GLFW headless);
  death tests for the asserts; zero-allocation tests for `poll`, `events` and `Input::update`.
- What a headless test cannot see (real keyboards, HiDPI screens, capture, gamepads) is checked by hand with
  `01_input_viewer`, and the step's commit says on which system.
- Samples: ByteRender is used by `02_render_window` only, a pinned commit of it (or `BYTEE_PLATFORM_BYTERENDER_DIR`), so
  that work going on in a sibling checkout does not reach our builds. CI leaves this sample out
  (`BYTEE_PLATFORM_BUILD_RENDER_SAMPLE=OFF`).
- Dear ImGui is fed from `Event` by a small bridge (`samples/imgui`) instead of its GLFW backend: no `GLFWwindow*` leaves
  the library, and the bridge shows whether the events are complete. It is tested on scripted windows.
