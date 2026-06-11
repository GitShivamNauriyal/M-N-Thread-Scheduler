#include "thread_control_block.hpp"
#include <stdexcept>

namespace mn_scheduler {

ThreadControlBlock::ThreadControlBlock(thread_func_t func, ucontext_t* next_context, std::size_t stack_size)
    : stack_(std::make_unique<uint8_t[]>(stack_size)), stack_size_(stack_size) {
    
    // Initialize the context to the current state
    if (getcontext(&context_) == -1) {
        throw std::runtime_error("getcontext failed to initialize TCB");
    }

    // Configure the stack for this context
    context_.uc_stack.ss_sp = stack_.get();
    context_.uc_stack.ss_size = stack_size_;
    context_.uc_stack.ss_flags = 0;

    // Set the context that will be resumed when this context finishes execution
    context_.uc_link = next_context;

    // Modify the context to jump to the provided function
    makecontext(&context_, func, 0);
}

} // namespace mn_scheduler
