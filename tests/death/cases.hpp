#pragma once

// Death test cases: each one commits a programmer error that must abort with an assert report (tests/CMakeLists.txt
// lists every case with the report it expects). No includes on purpose: assert_failure.cpp includes nothing but
// config.hpp (it forces asserts on).

namespace bytee::tests::death {

// The assert macro itself (assert_failure.cpp).
void assert_failure();

// The input API (input_misuse.cpp).
void dead_zone_radius();

// FrameClock (input_misuse.cpp).
void frame_clock_limit();

// Platforms and windows (platform_misuse.cpp).
void platform_before_window();
void poll_on_another_thread();
void window_on_another_thread();
void moved_from_window();
void negative_wait();
void push_window_change();

} // namespace bytee::tests::death
