# BytePlatform — Project Rules

BytePlatform is the window, event and input library of the ByteEngine family in C++23 (namespace `bytee::platform`).
Games, tools and samples program against one API; what talks to the operating system behind it is **chosen at build
time** (GLFW first). It knows no renderer and no game, and depends only on ByteMath. **Correctness, ease of use and
performance — none optional.**

- Design: `docs/architecture.md`
- Plan: `docs/roadmap.md`

## Workflow
1. One roadmap step at a time. Never implement beyond the current step.
2. Plan the step before coding it; discuss design changes first, update `docs/architecture.md`, then implement.
3. Every step ends with a from-scratch build of **every preset** (`debug`, `release`, `asan`, `tsan`), tests
   passing, samples building, `format_check` clean — then **one commit**. Judge every stage by its **exit code**,
   not only by searching logs for warnings.
4. If a step reveals a problem with an earlier decision, stop and raise it — never silently work around it.

## Zero-noise policy (100% clean)
- Configure, build, link and tests produce **zero warnings** (compiler, linker, CMake, third-party build scripts).
- Running tests produces no output beyond their own results.
- Fix root causes. Suppressing a message is only acceptable when it is provably harmless, and is documented where done.
- Code touching object lifetimes is verified under ASan+UBSan; anything claiming thread safety also under TSan.

## Architecture rules (non-negotiable)
1. Layering: `bytee::math` (ByteMath) ← `bytee::platform` (the API: events, input, descriptions; no OS) ← one
   implementation (`bytee::platform_glfw`, or `bytee::platform_scripted` for tests) ← user code. The API never includes
   an implementation; only `bytee::platform_glfw` knows GLFW.
2. **The implementation is chosen at build time** (architecture §4): the API's classes are declared once and defined
   by exactly one implementation library; a program links one. **No virtual dispatch.**
3. **No renderer.** BytePlatform never includes ByteRender or a graphics API; it hands out a `NativeHandle`. Only the
   samples use ByteRender.
4. Third-party code (GLFW, doctest) is linked `PRIVATE` to the module that needs it and never appears in public headers.
5. **No static classes, no singletons, no global mutable state.** Every object is an instance. Sole exception: GLFW's
   process-wide state, hidden in its implementation (architecture §10).
6. **A static `create()` exists only for the root object** (`Platform`), and touches no global state of ours. Everything
   else is created by its parent (`platform.create_window(...)`) and never outlives it (asserted).
7. **`Input` is plain data made from events.** It knows no window, platform or implementation, and can be copied.
8. **No user callbacks.** What happened is read after `poll()`.
9. **Everything that touches the OS runs on the main thread** (asserted: the thread that created the `Platform`).
   Other threads get values (`Event`, `Input`, sizes). `Platform::wake()` is the one thread-safe call.
10. The library does not log. Failures return `Result<T>` (`std::expected<T, Error>`), changes are events; programmer
    errors assert.

## Code organization (enforced in review)
1. **Public headers carry only the public API.** Internals live in `include/bytee/platform/detail/` (needed by inline
   code or implementations) or in private headers under `src/`, `front/` and the implementation directories.
   `Platform`'s and `Window`'s functions live in `front/` only; an implementation adds engine functions, never members.
2. **No parallel arrays where a struct fits**; descriptions are structs, collections hold structs.
3. **No sentinel values.** "None" is `std::optional`, an empty span, or an id's explicit invalid state. There is no
   `Key::Unknown`.
4. **Strong ids** (`WindowId`, `GamepadId`): distinct types, not interchangeable integers.
5. **One implementation per rule.** What a key press means for `Input` is written once, for every source of events.
6. **Small units.** Guidelines: a file ≤ ~300 lines, a function ≤ ~50 lines, one responsibility per class.
7. **Concrete types.** Keys and events are closed sets; no templates or interfaces to make them "generic".
8. **Don't churn good code.**

### Glossary (use these words consistently)
| Term | Meaning |
|---|---|
| platform | the connection to the operating system: opens windows, produces events (`Platform`) |
| window | one OS window (`Window`), named by its `WindowId` in events |
| event | one thing that happened, as plain data (`Event`) |
| poll | collecting what happened since the last poll (`Platform::poll`) |
| input | what is held, pressed and moved now, derived from events (`Input`) |
| down | held at the end of the frame |
| pressed / released | went down / up during the frame |
| frame | from one `Input::begin_frame` to the next |
| key | a physical key, named by its place on a US keyboard (`Key`); typed characters are *text* |
| capture | the cursor is hidden and unlimited by the window: mouse look |
| monitor | a screen the system knows (`Monitor`), named by its `MonitorId` while connected |
| fullscreen | a window that covers a monitor, without borders and without changing its resolution |
| points / pixels | the units of window sizes and the cursor / of the framebuffer (they differ on HiDPI screens) |
| native handle | what a renderer needs to present to a window (`NativeHandle`) |
| implementation | what is behind the API (`bytee::platform_glfw`, `bytee::platform_scripted`) |

## Performance rules
- No heap allocation, exceptions, RTTI or locks of ours in per-frame calls (polling, reading events, updating input);
  capacities are set when the platform is created. The zero-allocation tests check it.
- Neither we nor GLFW allocate in a poll (tested headless); the operating system may, which we cannot change
  (architecture §10).
- Asserts compile out in Release. Release builds use LTO.

## Error handling
- The library never throws.
- Fallible operations return `Result<T>`; create errors with `make_error(ErrorCode::X, "message {}", args...)`. An
  error from the OS or GLFW carries its text.
- Programmer errors: `BYTEE_PLATFORM_ASSERT(condition, "message {}", args...)` — on in Debug, compiled out otherwise
  (`BYTEE_PLATFORM_ASSERTS`: `AUTO` / `ON` / `OFF`).
- No `dynamic_cast` / `typeid`.

## Code style
- Types, classes, enums, concepts: `PascalCase` — `Window`, `WindowDesc`, `Key::Space`
- Functions, variables: `snake_case` — `create_window()`, `poll()`
- **Template parameters: `PascalCase_` (trailing underscore)** — `template <class Tag_>`
- Private members: trailing underscore — `events_`. Public fields of plain structs: plain — `desc.title`
- Constants: `k_` prefix — `k_max_gamepads`
- Macros: `BYTEE_PLATFORM_` prefix, `UPPER_SNAKE_CASE`
- Namespaces (all lowercase): `bytee::platform`, internals in `bytee::platform::detail`; ByteMath as `bytee::math`.
- Files: `snake_case.hpp` / `.cpp`, one main type per file; public headers under `include/bytee/platform/`. CMake
  modules: `snake_case.cmake`.
- Formatting enforced by `.clang-format` (4 spaces, 120 columns). Warnings are errors.
- Comments: plain `//`, explaining why and contracts (units, threads, who owns what); no Doxygen markup.

### Class / struct layout
In this order, omitting empty sections:
```cpp
class Example {
public:   // 1. public types: nested types and `using` aliases used outside the class
private:  // 2. member variables, plus private nested types used only internally
public:   // 3. public functions: constructors, destructor, operators, methods
private:  // 4. private functions, private constructors, friend declarations
};
```
Plain-data structs list their fields first, then any functions.

## Modern C++ (C++23)
- `std::span` instead of pointer + count; `std::expected` (as `Result<T>`) for fallible operations; `std::format`
  for messages; `std::variant` for closed sets (events, native handles).
- `enum class` always. `[[nodiscard]]`, `constexpr`, `noexcept` where they apply. Designated initializers for
  descriptions.
- `std::source_location` instead of `__FILE__` / `__LINE__`.
- No owning raw pointers or naked `new` / `delete`.
- Templates when they are the right fit, **always constrained with concepts**.

## Platforms & toolchain
- macOS, Windows, Linux (X11 and Wayland).
- C++23 with `std::expected`: Apple Clang 16+, Clang 17+, GCC 13+, MSVC 2022 (17.6+).
- Minimum CMake 3.25. ByteMath from the sibling directory when there is one (`BYTEE_PLATFORM_BYTEMATH_DIR`), else
  fetched. Fetched dependencies (ByteMath, GLFW, doctest) come via `FetchContent`, pinned by version or commit and
  SHA-256.
