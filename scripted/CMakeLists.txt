# bytee::platform_scripted — the implementation for tests, which script what happens (docs/architecture.md §11).
add_library(bytee_platform_scripted STATIC
    engine.cpp
    script.cpp
)
add_library(bytee::platform_scripted ALIAS bytee_platform_scripted)
target_include_directories(bytee_platform_scripted PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(bytee_platform_scripted PUBLIC bytee::platform)
bytee_platform_add_front(bytee_platform_scripted)
bytee_platform_configure_target(bytee_platform_scripted)
