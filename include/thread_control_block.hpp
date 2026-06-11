#pragma once

#include <ucontext.h>
#include <memory>
#include <cstdint>
#include <cstddef>

namespace mn_scheduler {

// The blueprints require strict C-style function pointers for the entry point
using thread_func_t = void (*)();

enum class Priority { HIGH, NORMAL, LOW };
enum class State { READY, RUNNING, BLOCKED, DEAD };

class ThreadControlBlock {
public:
    // Default stack size: 64KB as per blueprints
    static constexpr std::size_t DEFAULT_STACK_SIZE = 64 * 1024;

    // Constructs a new ThreadControlBlock
    explicit ThreadControlBlock(thread_func_t func, Priority priority = Priority::NORMAL, std::size_t stack_size = DEFAULT_STACK_SIZE);
    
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

    // State getters/setters
    Priority get_priority() const { return priority_; }
    void set_priority(Priority p) { priority_ = p; }

    State get_state() const { return state_; }
    void set_state(State s) { state_ = s; }

    int get_wait_cycles() const { return wait_cycles_; }
    void increment_wait_cycles() { wait_cycles_++; }
    void reset_wait_cycles() { wait_cycles_ = 0; }

    // Execute the user function
    void execute() { if (func_) func_(); }

private:
    ucontext_t context_;
    std::unique_ptr<uint8_t[]> stack_;
    std::size_t stack_size_;

    thread_func_t func_;
    Priority priority_;
    State state_;
    int wait_cycles_;
};

} // namespace mn_scheduler
