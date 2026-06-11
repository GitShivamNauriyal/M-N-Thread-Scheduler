#include <gtest/gtest.h>
#include "scheduler.hpp"
#include <atomic>

using namespace mn_scheduler;

static std::atomic<int> global_counter{0};

void concurrent_task() {
    for (int i = 0; i < 100; ++i) {
        global_counter++;
        // Yield to ensure heavy context switching across multiple cores
        Scheduler::yield();
    }
}

TEST(Phase4Test, MultiCoreMultiplexingOperational) {
    global_counter = 0;

    // Spawn 100 green threads
    for (int i = 0; i < 100; ++i) {
        Scheduler::spawn(concurrent_task, Priority::NORMAL);
    }

    // Start 4 OS workers to multiplex the 100 green threads
    Scheduler::start_workers(4);

    // Wait for all workers to complete all threads
    Scheduler::stop_workers();

    // 100 green threads * 100 increments = 10000
    ASSERT_EQ(global_counter.load(), 10000);
}
