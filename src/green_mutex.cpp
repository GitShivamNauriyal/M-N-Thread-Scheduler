#include "green_mutex.hpp"
#include "scheduler.hpp"

namespace mn_scheduler {

void GreenMutex::lock() {
    internal_mutex_.lock();
    if (!is_locked_) {
        is_locked_ = true;
        internal_mutex_.unlock();
        return;
    }
    
    // We must block. Scheduler::block will move our thread to wait_queue_ 
    // and UNLOCK internal_mutex_ automatically via Post-Swap Unlocking.
    Scheduler::block(wait_queue_, internal_mutex_);
}

void GreenMutex::unlock() {
    std::lock_guard<std::mutex> lock(internal_mutex_);
    if (wait_queue_.empty()) {
        is_locked_ = false;
        return;
    }
    
    auto next_thread = std::move(wait_queue_.front());
    wait_queue_.pop_front();
    
    Scheduler::unblock(std::move(next_thread));
}

} // namespace mn_scheduler
