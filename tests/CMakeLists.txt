bytee_platform_fetch_doctest()
find_package(Threads REQUIRED)

# One test executable per implementation, each linking only what it tests; one ctest entry per test file (doctest's
# source file filter), so ctest reports and runs them separately.
function(bytee_platform_add_test_executable name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "SOURCES;LIBRARIES")
    add_executable(${name} main.cpp ${arg_SOURCES})
    target_include_directories(${name} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(${name} PRIVATE bytee_platform_doctest Threads::Threads ${arg_LIBRARIES})
    bytee_platform_configure_target(${name})
    foreach(source IN LISTS arg_SOURCES)
        # contract/test_windows.cpp -> <name>.contract.test_windows
        string(REGEX REPLACE "\\.cpp$" "" stem "${source}")
        string(REPLACE "/" "." stem "${stem}")
        get_filename_component(file "${source}" NAME) # alone: compilers write the directories with / or \\
        add_test(NAME ${name}.${stem} COMMAND ${name} "--source-file=*${file}")
        # A filter that selects nothing would pass silently.
        set_tests_properties(${name}.${stem} PROPERTIES FAIL_REGULAR_EXPRESSION "test cases: +0 [|]")
    endforeach()
endfunction()

# The API on its own: errors, the assert macro, ids, events, input.
bytee_platform_add_test_executable(bytee_platform_api_tests
    SOURCES test_config.cpp test_config_disabled.cpp test_error.cpp test_event_queue.cpp test_frame_clock.cpp
            test_gamepad.cpp test_ids.cpp test_input.cpp test_key.cpp
    LIBRARIES bytee::platform
)

# Contract tests: behaviour every implementation must have, compiled once per implementation.
set(bytee_platform_contract_tests
    contract/test_fullscreen.cpp
    contract/test_platform.cpp
    contract/test_windows.cpp
)

bytee_platform_add_test_executable(bytee_platform_scripted_tests
    SOURCES ${bytee_platform_contract_tests}
            scripted/test_script.cpp
    LIBRARIES bytee::platform_scripted
)

if(BYTEE_PLATFORM_BUILD_GLFW)
    bytee_platform_add_test_executable(bytee_platform_glfw_tests
        SOURCES ${bytee_platform_contract_tests}
                glfw/test_gamepads.cpp
                glfw/test_glfw.cpp
                glfw/test_input.cpp
                glfw/test_key_map.cpp
        LIBRARIES bytee::platform_glfw glfw
    )
    # The implementation's private headers: test_glfw.cpp acts on the GLFW windows behind the API.
    target_include_directories(bytee_platform_glfw_tests PRIVATE "${PROJECT_SOURCE_DIR}/glfw")
endif()

# The samples' Dear ImGui bridge, on scripted windows.
if(TARGET bytee_platform_sample_imgui)
    bytee_platform_add_test_executable(bytee_platform_sample_tests
        SOURCES samples/test_imgui_bridge.cpp
        LIBRARIES bytee_platform_sample_imgui bytee::platform_scripted
    )
endif()

# Zero-allocation tests replace the global operator new (allocation/counting_allocator.cpp), so they are a program of
# their own; the replacement is added outside the per-file ctest entries.
bytee_platform_add_test_executable(bytee_platform_scripted_allocation_tests
    SOURCES allocation/test_scripted_allocations.cpp
    LIBRARIES bytee::platform_scripted
)
target_sources(bytee_platform_scripted_allocation_tests PRIVATE allocation/counting_allocator.cpp)

if(BYTEE_PLATFORM_BUILD_GLFW)
    bytee_platform_add_test_executable(bytee_platform_glfw_allocation_tests
        SOURCES allocation/test_glfw_allocations.cpp
        LIBRARIES bytee::platform_glfw glfw
    )
    target_sources(bytee_platform_glfw_allocation_tests PRIVATE allocation/counting_allocator.cpp)
    target_include_directories(bytee_platform_glfw_allocation_tests PRIVATE "${PROJECT_SOURCE_DIR}/glfw")
endif()

# Death tests: one program runs the case named by its argument, which must abort with the expected report. One ctest
# entry per case.
add_executable(bytee_platform_death_tests
    death/main.cpp death/assert_failure.cpp death/input_misuse.cpp death/platform_misuse.cpp
)
target_link_libraries(bytee_platform_death_tests PRIVATE bytee::platform_scripted Threads::Threads)
bytee_platform_configure_target(bytee_platform_death_tests)

function(bytee_platform_add_death_case name expected)
    add_test(NAME bytee_platform_death_tests.${name}
        COMMAND "${CMAKE_COMMAND}" "-DEXECUTABLE=$<TARGET_FILE:bytee_platform_death_tests>" "-DCASE=${name}"
                "-DEXPECTED=${expected}" -P "${CMAKE_CURRENT_SOURCE_DIR}/death/expect_abort.cmake"
    )
endfunction()

# The assert macro itself (asserts forced on in its source file, so it runs in every preset).
bytee_platform_add_death_case(assert_failure
    "tests[/\\\\]death[/\\\\]assert_failure.cpp:18: in '[^']*assert_failure[^']*'.*condition: slot < count.*message:   slot 7 out of range [[]0, 4[)]")

# The API's asserts (on in Debug presets, or with BYTEE_PLATFORM_ASSERTS=ON).
if(BYTEE_PLATFORM_ASSERTS STREQUAL "ON" OR (BYTEE_PLATFORM_ASSERTS STREQUAL "AUTO" AND CMAKE_BUILD_TYPE MATCHES "^(Debug|)$"))
    bytee_platform_add_death_case(dead_zone_radius "message:   dead zone radius 1 is not in [[]0, 1[)]")
    bytee_platform_add_death_case(frame_clock_limit "message:   longest frame of 0 s: must be finite and positive")
    bytee_platform_add_death_case(platform_before_window
        "message:   the platform is destroyed before 1 of its windows")
    bytee_platform_add_death_case(poll_on_another_thread
        "message:   called on another thread than the one that created the platform")
    bytee_platform_add_death_case(window_on_another_thread
        "message:   called on another thread than the one that created the platform")
    bytee_platform_add_death_case(moved_from_window "message:   the window was moved from")
    bytee_platform_add_death_case(negative_wait "message:   wait of -1 s: must be finite and not negative")
    bytee_platform_add_death_case(push_window_change "message:   push_event: window changes have their own functions")
endif()

# The sample starts, polls and stops without a display.
if(TARGET 01_input_viewer)
    add_test(NAME samples.01_input_viewer COMMAND 01_input_viewer --headless --frames 3)
endif()
