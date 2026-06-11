#pragma once

#include "thread_control_block.hpp"
#include <deque>
#include <memory>
#include <cstdint>

namespace mn_scheduler {

class Scheduler {
public:
    static constexpr int STARVATION_THRESHOLD = 5; // Number of cycles before promotion

    // Spawns a new green thread
    static void spawn(thread_func_t func, Priority priority = Priority::NORMAL);

    // Context switches back to the central hub loop
    static void yield();

    // The central event loop that dispatches threads
    static void run();

private:
    // Run Queues
    static std::deque<std::unique_ptr<ThreadControlBlock>> high_queue_;
    static std::deque<std::unique_ptr<ThreadControlBlock>> normal_queue_;
    static std::deque<std::unique_ptr<ThreadControlBlock>> low_queue_;

    // Hub State
    static thread_local ThreadControlBlock* current_thread_;
    static thread_local ucontext_t scheduler_context_;

    // Static wrapper function passed to makecontext
    static void thread_wrapper();

    // Helper algorithms
    static void age_queues();
    static std::unique_ptr<ThreadControlBlock> fetch_next_thread();
};

} // namespace mn_scheduler
