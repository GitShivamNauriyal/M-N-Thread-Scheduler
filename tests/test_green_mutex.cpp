#include <gtest/gtest.h>
#include "scheduler.hpp"
#include "green_mutex.hpp"

using namespace mn_scheduler;

static int non_atomic_counter = 0;
static GreenMutex green_mutex;

void mutex_task() {
    for (int i = 0; i < 1000; ++i) {
        green_mutex.lock();
        
        // Critical section
        int temp = non_atomic_counter;
        
        // Yield to intentionally try to cause race conditions while holding lock.
        // A standard std::mutex would freeze the OS worker here. GreenMutex correctly
        // maintains the lock while allowing the OS worker to execute other green threads!
        Scheduler::yield();
        
        non_atomic_counter = temp + 1;
        
        green_mutex.unlock();
    }
}

TEST(Phase5Test, UserSpaceSynchronization) {
    non_atomic_counter = 0;

    // Spawn 100 green threads trying to access the exact same non-atomic counter
    for (int i = 0; i < 100; ++i) {
        Scheduler::spawn(mutex_task, Priority::NORMAL);
    }

    // Start 4 OS workers
    Scheduler::start_workers(4);

    // Wait for all workers to complete
    Scheduler::stop_workers();

    // 100 green threads * 1000 increments = 100000
    ASSERT_EQ(non_atomic_counter, 100000);
}
