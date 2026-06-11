#pragma once

#include "thread_control_block.hpp"
#include <deque>
#include <memory>
#include <cstdint>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <vector>
#include <atomic>

namespace mn_scheduler {

class Scheduler {
public:
    static constexpr int STARVATION_THRESHOLD = 5; // Number of cycles before promotion

    // OS Thread Management
    static void start_workers(size_t num_workers = std::thread::hardware_concurrency());
    static void stop_workers();

    // Spawns a new green thread
    static void spawn(thread_func_t func, Priority priority = Priority::NORMAL);

    // Context switches back to the central hub loop
    static void yield();

    // User-Space Synchronization
    static void block(std::deque<std::unique_ptr<ThreadControlBlock>>& wait_queue, std::mutex& mtx);
    static void unblock(std::unique_ptr<ThreadControlBlock> thread);

private:
    // Run Queues
    static std::deque<std::unique_ptr<ThreadControlBlock>> high_queue_;
    static std::deque<std::unique_ptr<ThreadControlBlock>> normal_queue_;
    static std::deque<std::unique_ptr<ThreadControlBlock>> low_queue_;

    // Hub State
    static thread_local std::unique_ptr<ThreadControlBlock> running_thread_ptr_;
    static thread_local ThreadControlBlock* current_thread_;
    static thread_local ucontext_t scheduler_context_;
    static thread_local std::mutex* unlock_after_swap_;

    // Concurrency Primitives
    static std::mutex queue_mutex_;
    static std::condition_variable queue_cv_;
    static std::vector<std::thread> workers_;
    static std::atomic<bool> is_active_;

    // The central event loop that dispatches threads (executed by OS workers)
    static void run();

    // Static wrapper function passed to makecontext
    static void thread_wrapper();

    // Helper algorithms
    static void age_queues();
    static std::unique_ptr<ThreadControlBlock> fetch_next_thread();
};

} // namespace mn_scheduler
