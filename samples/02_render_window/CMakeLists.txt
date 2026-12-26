# ByteRender in a BytePlatform window. ByteRender is used here only: the libraries never depend on it. Its passes for
# the triangle and Dear ImGui are its own sample helpers (samples/common), compiled from its source tree, not copied.
bytee_platform_add_byterender(byterender_dir)
set(byterender_common "${byterender_dir}/samples/common")

# ByteRender's bytee_add_shaders for a target of ours (absolute paths). It finds its shader headers and script through
# PROJECT_SOURCE_DIR, which is ours here; the variable set in this function is what it sees.
function(add_byterender_shaders target)
    if(NOT BYTEE_GLSLANG_VALIDATOR)
        message(FATAL_ERROR "glslangValidator not found (install the Vulkan SDK, or glslang via Homebrew on macOS; or "
                            "configure with -DBYTEE_PLATFORM_BUILD_RENDER_SAMPLE=OFF)")
    endif()
    set(PROJECT_SOURCE_DIR "${byterender_dir}")
    bytee_add_shaders(${target} SOURCES ${ARGN})
endfunction()

add_library(bytee_platform_sample_imgui_pass STATIC "${byterender_common}/imgui_pass.cpp")
target_include_directories(bytee_platform_sample_imgui_pass SYSTEM PUBLIC "${byterender_common}")
target_link_libraries(bytee_platform_sample_imgui_pass PUBLIC bytee::render_graph bytee_platform_imgui)
add_byterender_shaders(bytee_platform_sample_imgui_pass "${byterender_common}/shaders/imgui.vert"
                                                        "${byterender_common}/shaders/imgui.frag")

add_executable(02_render_window main.cpp renderer.cpp)
target_include_directories(02_render_window PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../byterender")
target_link_libraries(02_render_window PRIVATE
    bytee::platform_glfw bytee_platform_sample_imgui bytee_platform_sample_imgui_pass)
add_byterender_shaders(02_render_window "${byterender_common}/shaders/triangle.vert"
                                        "${byterender_common}/shaders/vertex_color.frag")
bytee_platform_configure_target(02_render_window)
