cmake_minimum_required(VERSION 3.25)

# std::format needs macOS 13.3+ (libc++ availability). Must be set before project().
if(NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "13.3" CACHE STRING "Minimum macOS version")
endif()

project(BytePlatform
    VERSION 0.1.0
    DESCRIPTION "Windows, events and input (ByteEngine)"
    LANGUAGES CXX
)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(bytee_platform_options)
if(APPLE AND BYTEE_PLATFORM_BUILD_GLFW)
    enable_language(OBJCXX) # glfw/native_macos.mm
endif()
include(bytee_platform_compiler)
include(bytee_platform_dependencies)

if(PROJECT_IS_TOP_LEVEL)
    if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
    endif()
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin")
    bytee_platform_enable_sanitizers()
    bytee_platform_add_format_targets()
endif()

bytee_platform_add_bytemath()

# bytee::platform — the API: events, input, descriptions, errors. No OS (an implementation library defines the platform
# and its windows; docs/architecture.md §4).
add_library(bytee_platform STATIC
    src/error.cpp
    src/frame_clock.cpp
    src/gamepad.cpp
    src/input.cpp
    src/key.cpp
    src/validation.cpp
)
add_library(bytee::platform ALIAS bytee_platform)
target_include_directories(bytee_platform PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_compile_features(bytee_platform PUBLIC cxx_std_23)
target_link_libraries(bytee_platform PUBLIC bytee::math)
bytee_platform_configure_target(bytee_platform)
if(BYTEE_PLATFORM_ASSERTS STREQUAL "ON")
    target_compile_definitions(bytee_platform PUBLIC BYTEE_PLATFORM_ENABLE_ASSERTS)
elseif(BYTEE_PLATFORM_ASSERTS STREQUAL "OFF")
    target_compile_definitions(bytee_platform PUBLIC BYTEE_PLATFORM_DISABLE_ASSERTS)
endif()

# The front-end: every Platform and Window function, written once and compiled into each implementation, which supplies
# the engine functions (front/engine.hpp) and a "platform_impl.hpp" on its include path (docs/architecture.md §4).
function(bytee_platform_add_front target)
    target_sources(${target} PRIVATE
        "${PROJECT_SOURCE_DIR}/front/platform.cpp"
        "${PROJECT_SOURCE_DIR}/front/window.cpp"
    )
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/front")
endfunction()

# The implementations: a program links exactly one (docs/architecture.md §4).
if(BYTEE_PLATFORM_BUILD_GLFW)
    add_subdirectory(glfw)
endif()
add_subdirectory(scripted)

if(BYTEE_PLATFORM_BUILD_SAMPLES AND BYTEE_PLATFORM_BUILD_GLFW)
    add_subdirectory(samples)
endif()

if(BYTEE_PLATFORM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
