#pragma once
#include <mutex>
#include <deque>
#include <memory>
#include "thread_control_block.hpp"

namespace mn_scheduler {

class GreenMutex {
public:
    void lock();
    void unlock();

private:
    std::mutex internal_mutex_;
    bool is_locked_{false};
    std::deque<std::unique_ptr<ThreadControlBlock>> wait_queue_;
};

} // namespace mn_scheduler
