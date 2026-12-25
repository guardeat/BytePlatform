# Dependencies, pinned by SHA-256. The API depends only on ByteMath; doctest is for tests.

# Populate directly instead of through a sub-build, whose own cache records absolute paths: after the project directory
# is moved, `cmake --fresh` is then enough (CMake 3.30+; older versions need the build directory deleted).
if(POLICY CMP0168)
    cmake_policy(SET CMP0168 NEW)
endif()
include(FetchContent)

# doctest: header-only test framework; its own CMake is not used.
function(bytee_platform_fetch_doctest)
    if(TARGET bytee_platform_doctest)
        return()
    endif()
    FetchContent_Declare(doctest
        URL https://github.com/doctest/doctest/archive/refs/tags/v2.4.12.tar.gz
        URL_HASH SHA256=73381c7aa4dee704bd935609668cf41880ea7f19fa0504a200e13b74999c2d70
        SOURCE_SUBDIR do-not-build
    )
    FetchContent_MakeAvailable(doctest)
    add_library(bytee_platform_doctest INTERFACE)
    target_include_directories(bytee_platform_doctest SYSTEM INTERFACE "${doctest_SOURCE_DIR}")
endfunction()

# ByteMath: header-only, from BYTEE_PLATFORM_BYTEMATH_DIR (the sibling directory, when there is one) or else fetched,
# unless the parent project already provides bytee::math. Its own CMake is added by hand (SOURCE_SUBDIR do-not-build)
# because FetchContent_Declare knows EXCLUDE_FROM_ALL only since CMake 3.28.
function(bytee_platform_add_bytemath)
    if(TARGET bytee::math)
        return()
    endif()
    set(source_dir "${BYTEE_PLATFORM_BYTEMATH_DIR}")
    if(NOT source_dir)
        FetchContent_Declare(bytemath
            URL https://github.com/guardeat/ByteMath/archive/da0c4bc5ce6247b3a736b679a5076e192ec36e1d.tar.gz
            URL_HASH SHA256=a1b3a8b280e2a25eb46ea9e1a62161cc94cd596616299362a92ca0ce54fef6cb
            SOURCE_SUBDIR do-not-build
        )
        FetchContent_MakeAvailable(bytemath)
        set(source_dir "${bytemath_SOURCE_DIR}")
    elseif(NOT EXISTS "${source_dir}/CMakeLists.txt")
        message(FATAL_ERROR "ByteMath not found in BYTEE_PLATFORM_BYTEMATH_DIR='${source_dir}'")
    endif()
    add_subdirectory("${source_dir}" "${PROJECT_BINARY_DIR}/_deps/bytemath" EXCLUDE_FROM_ALL)
endfunction()
