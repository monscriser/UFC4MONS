// bbport: GPU-side assertion failures stop the port with exit code 23.
#ifdef _WIN32
#include "bb_win_compat.h"
#else
#include <execinfo.h>
#endif
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include "common/assert.h"
#include "common/logging/log.h"
#include <chrono>
#include <thread>

// bb-probe (probe.c): set while the port restarts itself through run.sh. The device fd is closed
// before exec; Vulkan calls failing then are not errors: this thread waits for the exec instead.
extern "C" __attribute__((weak)) volatile int runtime_restarting; // absent in the tests

/// ufc4mons: this thread works ahead on data the game may not have finished (vk_pipeline_cache.cpp,
/// TranslateEarly): the assertion takes the way of a bad guest address, back to its recovery point.
thread_local bool bb_assert_recovers = false;

void assert_fail_impl() {
    if (bb_assert_recovers) {
        std::fputs("GPU: a shader translated ahead was given up; the GPU thread translates it\n", stdout);
        *reinterpret_cast<volatile int*>(uintptr_t{8}) = 0;
    }
    if (&runtime_restarting && runtime_restarting) {
        for (;;) {
            std::this_thread::sleep_for(std::chrono::hours(1));
        }
    }
    std::fflush(stdout);
    std::fputs("STOP: GPU library assertion failed (see GPU log above)\n", stderr);
    // ufc4mons: who asked for it (module+offset): the only trace a player's log has.
    std::fflush(stderr);
    void* frames[24];
    backtrace_symbols_fd(frames, backtrace(frames, 24), 2);
    std::_Exit(23);
}

[[noreturn]] void unreachable_impl() {
    assert_fail_impl();
    throw std::runtime_error("Unreachable code");
}

void assert_fail_debug_msg(const char* msg) {
    LOG_CRITICAL(Debug, "Assertion Failed!\n{}", msg);
    assert_fail_impl();
}
