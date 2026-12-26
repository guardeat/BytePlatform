# bytee::platform_fake — a scripted implementation for tests (docs/architecture.md §11).
add_library(bytee_platform_fake STATIC
    engine.cpp
    script.cpp
)
add_library(bytee::platform_fake ALIAS bytee_platform_fake)
target_include_directories(bytee_platform_fake PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(bytee_platform_fake PUBLIC bytee::platform)
bytee_platform_add_front(bytee_platform_fake)
bytee_platform_configure_target(bytee_platform_fake)
