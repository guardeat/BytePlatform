# Dependencies, pinned by SHA-256. The API depends only on ByteMath; GLFW is for bytee::platform_glfw, doctest for
# tests, Dear ImGui and ByteRender for samples.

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
    # doctest only declares std::ostream by default, which MSVC's standard library does not get along with.
    target_compile_definitions(bytee_platform_doctest INTERFACE DOCTEST_CONFIG_USE_STD_HEADERS)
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

# GLFW for bytee::platform_glfw (linked privately), unless the parent project already provides it. Built with its own
# CMake, without docs, tests, examples and install rules; third-party code, so without warnings.
function(bytee_platform_fetch_glfw)
    if(TARGET glfw)
        return()
    endif()
    foreach(option IN ITEMS GLFW_BUILD_DOCS GLFW_BUILD_TESTS GLFW_BUILD_EXAMPLES GLFW_INSTALL)
        set(${option} OFF CACHE BOOL "" FORCE)
    endforeach()
    FetchContent_Declare(glfw
        URL https://github.com/glfw/glfw/archive/refs/tags/3.4.tar.gz
        URL_HASH SHA256=c038d34200234d071fae9345bc455e4a8f2f544ab60150765d7704e08f3dac01
        SYSTEM
    )
    FetchContent_MakeAvailable(glfw)
    if(MSVC)
        target_compile_options(glfw PRIVATE /W0)
    else()
        target_compile_options(glfw PRIVATE -w)
    endif()
endfunction()

# Dear ImGui, without any of its backends: samples/imgui feeds it. The version ByteRender's ImGui pass is written for.
function(bytee_platform_fetch_imgui)
    FetchContent_Declare(imgui
        URL https://github.com/ocornut/imgui/archive/refs/tags/v1.91.9b.tar.gz
        URL_HASH SHA256=8e1bbc76c71d74fef2fb85db7e7ca8eba13d6a86623c54992b60162db554ffdb
        SOURCE_SUBDIR do-not-build
    )
    FetchContent_MakeAvailable(imgui)
    add_library(bytee_platform_imgui STATIC
        "${imgui_SOURCE_DIR}/imgui.cpp" "${imgui_SOURCE_DIR}/imgui_demo.cpp" "${imgui_SOURCE_DIR}/imgui_draw.cpp"
        "${imgui_SOURCE_DIR}/imgui_tables.cpp" "${imgui_SOURCE_DIR}/imgui_widgets.cpp"
    )
    target_include_directories(bytee_platform_imgui SYSTEM PUBLIC "${imgui_SOURCE_DIR}")
    target_compile_features(bytee_platform_imgui PUBLIC cxx_std_23)
    if(MSVC)
        target_compile_options(bytee_platform_imgui PRIVATE /W0)
    else()
        target_compile_options(bytee_platform_imgui PRIVATE -w)
    endif()
endfunction()

# ByteRender for samples/02_render_window, from BYTEE_PLATFORM_BYTERENDER_DIR or else fetched. Its libraries only.
function(bytee_platform_add_byterender out_dir)
    set(source_dir "${BYTEE_PLATFORM_BYTERENDER_DIR}")
    if(NOT source_dir)
        FetchContent_Declare(byterender
            URL https://github.com/guardeat/ByteRender/archive/a0b5f0664abc8e6c33eb878a0da412da4bae42a3.tar.gz
            URL_HASH SHA256=f3922cf8d8b79fb36a009ce37db15d5e89d19b987fd53eec908d5425d782835b
            SOURCE_SUBDIR do-not-build
        )
        FetchContent_MakeAvailable(byterender)
        set(source_dir "${byterender_SOURCE_DIR}")
    elseif(NOT EXISTS "${source_dir}/CMakeLists.txt")
        message(FATAL_ERROR "ByteRender not found in BYTEE_PLATFORM_BYTERENDER_DIR='${source_dir}'")
    endif()
    add_subdirectory("${source_dir}" "${PROJECT_BINARY_DIR}/_deps/byterender" EXCLUDE_FROM_ALL)
    set(${out_dir} "${source_dir}" PARENT_SCOPE)
endfunction()
