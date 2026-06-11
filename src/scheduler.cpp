#include "scheduler.hpp"

namespace mn_scheduler {

// Initialize static members
std::deque<std::unique_ptr<ThreadControlBlock>> Scheduler::high_queue_;
std::deque<std::unique_ptr<ThreadControlBlock>> Scheduler::normal_queue_;
std::deque<std::unique_ptr<ThreadControlBlock>> Scheduler::low_queue_;

thread_local ThreadControlBlock *Scheduler::current_thread_ = nullptr;
thread_local ucontext_t Scheduler::scheduler_context_;

void Scheduler::spawn(thread_func_t func, Priority priority) {
  auto tcb = std::make_unique<ThreadControlBlock>(func, priority);

  // The Hub Context will be resumed when this thread finishes
  tcb->get_context()->uc_link = &scheduler_context_;

  // Bind to the static wrapper
  makecontext(tcb->get_context(), thread_wrapper, 0);

  if (priority == Priority::HIGH) {
    high_queue_.push_back(std::move(tcb));
  } else if (priority == Priority::NORMAL) {
    normal_queue_.push_back(std::move(tcb));
  } else {
    low_queue_.push_back(std::move(tcb));
  }
}

void Scheduler::yield() {
  if (current_thread_) {
    current_thread_->set_state(State::READY);
    swapcontext(current_thread_->get_context(), &scheduler_context_);
  }
}

void Scheduler::thread_wrapper() {
  if (current_thread_) {
    current_thread_->execute();
    current_thread_->set_state(State::DEAD);
  }
  // Implicitly returns via uc_link back to scheduler_context_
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
    auto next_thread = fetch_next_thread();
    if (!next_thread)
      break; // All queues empty, we are done!

    current_thread_ = next_thread.get();
    current_thread_->set_state(State::RUNNING);

    // Context switch into the thread
    swapcontext(&scheduler_context_, current_thread_->get_context());

    // We return here either because the thread yielded, or it finished
    if (current_thread_->get_state() == State::DEAD) {
      // The unique_ptr will go out of scope at the end of this block, safely
      // freeing the stack. Do not re-queue.
    } else {
      // Thread yielded, requeue it
      current_thread_->reset_wait_cycles();
      if (current_thread_->get_priority() == Priority::HIGH) {
        high_queue_.push_back(std::move(next_thread));
      } else if (current_thread_->get_priority() == Priority::NORMAL) {
        normal_queue_.push_back(std::move(next_thread));
      } else {
        low_queue_.push_back(std::move(next_thread));
      }
    }

    // Apply starvation prevention
    age_queues();
  }

  current_thread_ = nullptr;
}

} // namespace mn_scheduler
