# User-facing build options. See docs/architecture.md §14.

set(BYTEE_PLATFORM_ASSERTS "AUTO" CACHE STRING "BYTEE_PLATFORM_ASSERT: AUTO (unless NDEBUG), ON, OFF")
set_property(CACHE BYTEE_PLATFORM_ASSERTS PROPERTY STRINGS AUTO ON OFF)
if(NOT BYTEE_PLATFORM_ASSERTS MATCHES "^(AUTO|ON|OFF)$")
    message(FATAL_ERROR "BYTEE_PLATFORM_ASSERTS='${BYTEE_PLATFORM_ASSERTS}' is invalid. Valid values: AUTO, ON, OFF")
endif()

option(BYTEE_PLATFORM_WARNINGS_AS_ERRORS "Treat warnings as errors in BytePlatform targets" ON)
option(BYTEE_PLATFORM_LTO "Link-time optimization for Release builds" ${PROJECT_IS_TOP_LEVEL})
option(BYTEE_PLATFORM_BUILD_GLFW "Build the GLFW implementation (bytee::platform_glfw, fetches GLFW)" ON)
option(BYTEE_PLATFORM_BUILD_TESTS "Build BytePlatform tests" ${PROJECT_IS_TOP_LEVEL})
option(BYTEE_PLATFORM_BUILD_SAMPLES "Build BytePlatform samples (they need the GLFW implementation)"
    ${PROJECT_IS_TOP_LEVEL})
option(BYTEE_PLATFORM_BUILD_RENDER_SAMPLE
    "Build the sample that uses ByteRender (fetches it; needs glslangValidator, and Vulkan to run)" ON)
set(BYTEE_PLATFORM_BYTERENDER_DIR "" CACHE PATH
    "ByteRender source directory for that sample; empty: fetch the pinned version")

set(BYTEE_PLATFORM_SANITIZE "" CACHE STRING "Sanitizer for top-level builds: address (ASan+UBSan) or thread (TSan)")
set_property(CACHE BYTEE_PLATFORM_SANITIZE PROPERTY STRINGS "" address thread)
if(NOT BYTEE_PLATFORM_SANITIZE MATCHES "^(|address|thread)$")
    message(FATAL_ERROR "BYTEE_PLATFORM_SANITIZE='${BYTEE_PLATFORM_SANITIZE}' is invalid. Valid values: address, thread")
endif()

set(bytemath_sibling "${PROJECT_SOURCE_DIR}/../ByteMath")
if(NOT EXISTS "${bytemath_sibling}/CMakeLists.txt")
    set(bytemath_sibling "")
endif()
set(BYTEE_PLATFORM_BYTEMATH_DIR "${bytemath_sibling}" CACHE PATH
    "ByteMath source directory (used unless a bytee::math target already exists); empty: fetch the pinned version")
