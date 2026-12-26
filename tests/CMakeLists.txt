bytee_platform_fetch_doctest()

# One test executable per implementation, each linking only what it tests; one ctest entry per test file (doctest's
# source file filter), so ctest reports and runs them separately.
function(bytee_platform_add_test_executable name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "SOURCES;LIBRARIES")
    add_executable(${name} main.cpp ${arg_SOURCES})
    target_include_directories(${name} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(${name} PRIVATE bytee_platform_doctest ${arg_LIBRARIES})
    bytee_platform_configure_target(${name})
    foreach(source IN LISTS arg_SOURCES)
        get_filename_component(stem "${source}" NAME_WE)
        add_test(NAME ${name}.${stem} COMMAND ${name} "--source-file=*${source}")
        # A filter that selects nothing would pass silently.
        set_tests_properties(${name}.${stem} PROPERTIES FAIL_REGULAR_EXPRESSION "test cases: +0 [|]")
    endforeach()
endfunction()

# The API on its own: errors, the assert macro, ids, input.
bytee_platform_add_test_executable(bytee_platform_api_tests
    SOURCES test_config.cpp test_config_disabled.cpp test_error.cpp test_gamepad.cpp test_ids.cpp test_input.cpp
    LIBRARIES bytee::platform
)

# Death tests: one program runs the case named by its argument, which must abort with the expected report. One ctest
# entry per case.
add_executable(bytee_platform_death_tests death/main.cpp death/assert_failure.cpp death/input_misuse.cpp)
target_link_libraries(bytee_platform_death_tests PRIVATE bytee::platform)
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
endif()
