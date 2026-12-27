# bytee::platform_glfw — the API implemented with GLFW (docs/architecture.md §10). GLFW is private: no header of it is
# needed to use the library.
bytee_platform_fetch_glfw()

if(APPLE)
    set(system_sources native_macos.mm fullscreen_macos.mm) # OBJCXX is enabled by the top-level CMakeLists
elseif(WIN32)
    set(system_sources native_win32.cpp fullscreen.cpp)
else()
    set(system_sources native_linux.cpp fullscreen.cpp) # X11 and Wayland, chosen by GLFW at run time
endif()

add_library(bytee_platform_glfw STATIC
    cursors.cpp
    engine_platform.cpp
    engine_monitors.cpp
    engine_window.cpp
    gamepads.cpp
    input_callbacks.cpp
    key_map.cpp
    session.cpp
    ${system_sources}
)
add_library(bytee::platform_glfw ALIAS bytee_platform_glfw)
target_link_libraries(bytee_platform_glfw PUBLIC bytee::platform PRIVATE glfw)
if(APPLE)
    target_link_libraries(bytee_platform_glfw PRIVATE "-framework AppKit" "-framework QuartzCore")
endif()
bytee_platform_add_front(bytee_platform_glfw)
bytee_platform_configure_target(bytee_platform_glfw)
