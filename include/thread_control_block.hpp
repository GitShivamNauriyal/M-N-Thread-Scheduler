#pragma once

#include <ucontext.h>
#include <memory>
#include <cstdint>
#include <cstddef>

namespace mn_scheduler {

// The blueprints require strict C-style function pointers for the entry point
using thread_func_t = void (*)();

class ThreadControlBlock {
public:
    // Default stack size: 64KB as per blueprints
    static constexpr std::size_t DEFAULT_STACK_SIZE = 64 * 1024;

    // Constructs a new ThreadControlBlock ready to execute the given function
    // next_context points to the context to jump to when this thread finishes.
    explicit ThreadControlBlock(thread_func_t func, ucontext_t* next_context = nullptr, std::size_t stack_size = DEFAULT_STACK_SIZE);
    
    // Default destructor handles RAII cleanup of stack automatically via unique_ptr
    ~ThreadControlBlock() = default;

    // Delete copy semantics
    ThreadControlBlock(const ThreadControlBlock&) = delete;
    ThreadControlBlock& operator=(const ThreadControlBlock&) = delete;

    // Allow move semantics
    ThreadControlBlock(ThreadControlBlock&&) = default;
    ThreadControlBlock& operator=(ThreadControlBlock&&) = default;

    // Get the underlying context
    ucontext_t* get_context() { return &context_; }

private:
    ucontext_t context_;
    std::unique_ptr<uint8_t[]> stack_;
    std::size_t stack_size_;
};

} // namespace mn_scheduler
