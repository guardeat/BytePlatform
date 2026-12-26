# Dear ImGui fed from BytePlatform's events. Needs no implementation of the platform and no renderer.
bytee_platform_fetch_imgui()
add_library(bytee_platform_sample_imgui STATIC imgui_bridge.cpp imgui_keys.cpp)
target_include_directories(bytee_platform_sample_imgui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(bytee_platform_sample_imgui PUBLIC bytee::platform bytee_platform_imgui)
bytee_platform_configure_target(bytee_platform_sample_imgui)
