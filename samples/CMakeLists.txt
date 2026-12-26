# BytePlatform samples, on the GLFW implementation.
add_subdirectory(imgui)
add_subdirectory(01_input_viewer)
if(BYTEE_PLATFORM_BUILD_RENDER_SAMPLE)
    add_subdirectory(02_render_window)
endif()
