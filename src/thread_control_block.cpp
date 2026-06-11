#include "thread_control_block.hpp"
#include <stdexcept>

namespace mn_scheduler {

ThreadControlBlock::ThreadControlBlock(thread_func_t func, Priority priority,
                                       std::size_t stack_size)
    : stack_(std::make_unique<uint8_t[]>(stack_size)), stack_size_(stack_size),
      func_(func), priority_(priority), state_(State::READY), wait_cycles_(0) {

  // Initialize the context to the current state
  if (getcontext(&context_) == -1) {
    throw std::runtime_error("getcontext failed to initialize TCB");
  }

  // Configure the stack for this context
  context_.uc_stack.ss_sp = stack_.get();
  context_.uc_stack.ss_size = stack_size_;
  context_.uc_stack.ss_flags = 0;

  // We do NOT set uc_link here or bind makecontext here.
  // The Scheduler will configure uc_link to point to the Hub context and
  // bind makecontext to a static wrapper function before execution.
}

} // namespace mn_scheduler
