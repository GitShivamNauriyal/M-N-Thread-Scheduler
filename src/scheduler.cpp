#include "scheduler.hpp"

namespace mn_scheduler {

// Initialize static members
std::deque<std::unique_ptr<ThreadControlBlock>> Scheduler::high_queue_;
std::deque<std::unique_ptr<ThreadControlBlock>> Scheduler::normal_queue_;
std::deque<std::unique_ptr<ThreadControlBlock>> Scheduler::low_queue_;

thread_local std::unique_ptr<ThreadControlBlock> Scheduler::running_thread_ptr_ = nullptr;
thread_local ThreadControlBlock* Scheduler::current_thread_ = nullptr;
thread_local ucontext_t Scheduler::scheduler_context_;
thread_local std::mutex* Scheduler::unlock_after_swap_ = nullptr;

std::mutex Scheduler::queue_mutex_;
std::condition_variable Scheduler::queue_cv_;
std::vector<std::thread> Scheduler::workers_;
std::atomic<bool> Scheduler::is_active_{false};

void Scheduler::start_workers(size_t num_workers) {
    if (is_active_) return;
    is_active_ = true;
    for (size_t i = 0; i < num_workers; ++i) {
        workers_.emplace_back(&Scheduler::run);
    }
}

void Scheduler::stop_workers() {
    is_active_ = false;
    queue_cv_.notify_all();
    for (auto& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
    workers_.clear();
}

void Scheduler::spawn(thread_func_t func, Priority priority) {
  auto tcb = std::make_unique<ThreadControlBlock>(func, priority);

  // Bind to the static wrapper
  makecontext(tcb->get_context(), thread_wrapper, 0);

  {
      std::lock_guard<std::mutex> lock(queue_mutex_);
      if (priority == Priority::HIGH) {
        high_queue_.push_back(std::move(tcb));
      } else if (priority == Priority::NORMAL) {
        normal_queue_.push_back(std::move(tcb));
      } else {
        low_queue_.push_back(std::move(tcb));
      }
  }
  queue_cv_.notify_one();
}

void Scheduler::yield() {
  if (current_thread_) {
    current_thread_->set_state(State::READY);
    swapcontext(current_thread_->get_context(), &scheduler_context_);
  }
}

void Scheduler::block(std::deque<std::unique_ptr<ThreadControlBlock>>& wait_queue, std::mutex& mtx) {
  {
      std::lock_guard<std::mutex> lock(queue_mutex_);
      if (running_thread_ptr_) {
          running_thread_ptr_->set_state(State::BLOCKED);
          wait_queue.push_back(std::move(running_thread_ptr_));
      }
  }
  
  // Register the mutex to be unlocked *after* context swap completes
  unlock_after_swap_ = &mtx;
  swapcontext(current_thread_->get_context(), &scheduler_context_);
}

void Scheduler::unblock(std::unique_ptr<ThreadControlBlock> thread) {
  if (!thread) return;
  
  std::lock_guard<std::mutex> lock(queue_mutex_);
  thread->set_state(State::READY);
  thread->reset_wait_cycles();
  
  if (thread->get_priority() == Priority::HIGH) {
      high_queue_.push_back(std::move(thread));
  } else if (thread->get_priority() == Priority::NORMAL) {
      normal_queue_.push_back(std::move(thread));
  } else {
      low_queue_.push_back(std::move(thread));
  }
  queue_cv_.notify_one();
}

void Scheduler::thread_wrapper() {
  if (current_thread_) {
    current_thread_->execute();
    current_thread_->set_state(State::DEAD);
    
    // Explicitly swap back to the executing worker's hub context.
    // This perfectly bypasses the static `uc_link` limitation and allows OS workers to 
    // independently pick up and finish green threads safely!
    swapcontext(current_thread_->get_context(), &scheduler_context_);
  }
}

std::unique_ptr<ThreadControlBlock> Scheduler::fetch_next_thread() {
  if (!high_queue_.empty()) {
    auto t = std::move(high_queue_.front());
    high_queue_.pop_front();
    return t;
  }
  if (!normal_queue_.empty()) {
    auto t = std::move(normal_queue_.front());
    normal_queue_.pop_front();
    return t;
  }
  if (!low_queue_.empty()) {
    auto t = std::move(low_queue_.front());
    low_queue_.pop_front();
    return t;
  }
  return nullptr;
}

void Scheduler::age_queues() {
  // Promote normal threads to high if starved
  for (auto it = normal_queue_.begin(); it != normal_queue_.end();) {
    (*it)->increment_wait_cycles();
    if ((*it)->get_wait_cycles() >= STARVATION_THRESHOLD) {
      (*it)->reset_wait_cycles();
      (*it)->set_priority(Priority::HIGH);
      high_queue_.push_back(std::move(*it));
      it = normal_queue_.erase(it);
    } else {
      ++it;
    }
  }

  // Promote low threads to normal if starved
  for (auto it = low_queue_.begin(); it != low_queue_.end();) {
    (*it)->increment_wait_cycles();
    if ((*it)->get_wait_cycles() >= STARVATION_THRESHOLD) {
      (*it)->reset_wait_cycles();
      (*it)->set_priority(Priority::NORMAL);
      normal_queue_.push_back(std::move(*it));
      it = low_queue_.erase(it);
    } else {
      ++it;
    }
  }
}

void Scheduler::run() {
    while (true) {
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);

            if (running_thread_ptr_) {
                if (running_thread_ptr_->get_state() == State::DEAD) {
                    running_thread_ptr_.reset();
                } else if (running_thread_ptr_->get_state() == State::BLOCKED) {
                    // It was moved to a wait queue inside block(), so we must relinquish ownership
                    running_thread_ptr_.release();
                } else {
                    running_thread_ptr_->reset_wait_cycles();
                    if (running_thread_ptr_->get_priority() == Priority::HIGH) {
                        high_queue_.push_back(std::move(running_thread_ptr_));
                    } else if (running_thread_ptr_->get_priority() == Priority::NORMAL) {
                        normal_queue_.push_back(std::move(running_thread_ptr_));
                    } else {
                        low_queue_.push_back(std::move(running_thread_ptr_));
                    }
                }
            }

            queue_cv_.wait(lock, [] {
                return !high_queue_.empty() || !normal_queue_.empty() || !low_queue_.empty() || !is_active_;
            });

            if (!is_active_ && high_queue_.empty() && normal_queue_.empty() && low_queue_.empty()) {
                break;
            }

            age_queues();
            running_thread_ptr_ = fetch_next_thread();
            current_thread_ = running_thread_ptr_.get();
        }

        if (current_thread_) {
            current_thread_->set_state(State::RUNNING);
            swapcontext(&scheduler_context_, current_thread_->get_context());
            
            // Post-Swap Unlocking mechanism: safely unlock the mutex now that the green thread is suspended!
            if (unlock_after_swap_) {
                unlock_after_swap_->unlock();
                unlock_after_swap_ = nullptr;
            }
        }
    }
    
    current_thread_ = nullptr;
}

} // namespace mn_scheduler
