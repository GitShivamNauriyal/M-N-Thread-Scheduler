#include <gtest/gtest.h>
#include "scheduler.hpp"

using namespace mn_scheduler;

static std::vector<int> execution_order;

void high_priority_task() {
    execution_order.push_back(1);
}

void normal_priority_task() {
    execution_order.push_back(2);
}

void low_priority_starved_task() {
    // This task yields a few times to test aging and starvation prevention
    for (int i = 0; i < 3; ++i) {
        execution_order.push_back(3);
        Scheduler::yield();
    }
}

TEST(Phase3Test, PriorityAgingAndYieldingFunctional) {
    execution_order.clear();

    // Spawn a low priority task that yields
    Scheduler::spawn(low_priority_starved_task, Priority::LOW);
    
    // Spawn some higher priority tasks
    Scheduler::spawn(normal_priority_task, Priority::NORMAL);
    Scheduler::spawn(high_priority_task, Priority::HIGH);

    // Run the scheduler hub with 1 worker to ensure deterministic sequence
    Scheduler::start_workers(1);
    Scheduler::stop_workers();

    // Expected logic:
    // 1. HIGH queue runs first (task 1)
    // 2. NORMAL queue runs second (task 2)
    // 3. LOW queue runs third (task 3 yields)
    // 4. LOW queue runs again, yields again, until finished
    
    ASSERT_EQ(execution_order.size(), 5);
    ASSERT_EQ(execution_order[0], 1); // High priority goes first
    ASSERT_EQ(execution_order[1], 2); // Normal priority goes second
    ASSERT_EQ(execution_order[2], 3); // Low priority starts
    ASSERT_EQ(execution_order[3], 3); // Low priority resumes
    ASSERT_EQ(execution_order[4], 3); // Low priority finishes
}
