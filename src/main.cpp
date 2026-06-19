#include <iostream>
#include <mutex>
#include <chrono>
#include <thread>
#include <sstream>
#include <string>
#include <vector>
#include <atomic>
#include "scheduler.hpp"
#include "green_mutex.hpp"

using namespace mn_scheduler;

std::mutex io_mutex;
GreenMutex shared_resource;

// ============================================================================
// Simple Visual Demonstration
// ============================================================================

void log(const std::string& color, const std::string& prefix, const std::string& msg) {
    std::lock_guard<std::mutex> lock(io_mutex);
    std::stringstream ss;
    ss << color << "[OS Worker " << std::this_thread::get_id() << "] " 
       << prefix << " " << msg << "\033[0m\n";
    std::cout << ss.str();
}

void task_high() {
    log("\033[32m", "[HIGH  ]", "Started executing.");
    log("\033[32m", "[HIGH  ]", "Attempting to lock GreenMutex...");
    shared_resource.lock();
    log("\033[32m", "[HIGH  ]", "Lock acquired! Entering critical section.");
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    log("\033[32m", "[HIGH  ]", "Finished critical section. Releasing lock.");
    shared_resource.unlock();
    log("\033[32m", "[HIGH  ]", "Task complete. Dying.");
}

void task_normal() {
    log("\033[34m", "[NORMAL]", "Started executing.");
    log("\033[34m", "[NORMAL]", "Yielding context voluntarily...");
    Scheduler::yield();
    log("\033[34m", "[NORMAL]", "Resumed after yield! Attempting to lock GreenMutex...");
    shared_resource.lock();
    log("\033[34m", "[NORMAL]", "Lock acquired! Entering critical section.");
    shared_resource.unlock();
    log("\033[34m", "[NORMAL]", "Lock released. Task complete. Dying.");
}

void task_low() {
    log("\033[31m", "[LOW   ]", "Started executing. Vulnerable to starvation.");
    log("\033[31m", "[LOW   ]", "Yielding context to trigger Priority Aging...");
    Scheduler::yield();
    log("\033[31m", "[LOW   ]", "Resumed! Priority Aging successfully bumped me up.");
    log("\033[31m", "[LOW   ]", "Task complete. Dying.");
}

void run_simple_demo() {
    std::cout << "=================================================\n";
    std::cout << " M:N Green Thread Scheduler Demonstration\n";
    std::cout << "=================================================\n\n";

    Scheduler::spawn(task_low, Priority::LOW);
    Scheduler::spawn(task_normal, Priority::NORMAL);
    Scheduler::spawn(task_high, Priority::HIGH);

    std::cout << "[Main] Spawning 2 physical OS Worker Threads...\n\n";
    Scheduler::start_workers(2);
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    std::cout << "\n[Main] Shutting down workers...\n";
    Scheduler::stop_workers();
    std::cout << "=================================================\n";
}

// ============================================================================
// Complex Load Testing Demonstration
// ============================================================================

static std::atomic<int> complex_counter{0};
static int non_atomic_counter = 0;

// Heavily contested critical section simulating real-world race conditions
void complex_task_mutex() {
    for (int i = 0; i < 100; ++i) {
        shared_resource.lock();
        int temp = non_atomic_counter;
        // Yield while holding the GreenMutex to force context-switch racing
        Scheduler::yield(); 
        non_atomic_counter = temp + 1;
        shared_resource.unlock();
    }
}

// Pure context switching throughput
void complex_task_no_mutex() {
    for (int i = 0; i < 100; ++i) {
        complex_counter.fetch_add(1, std::memory_order_relaxed);
        Scheduler::yield();
    }
}

void run_complex_demo(int workers, int high, int normal, int low, bool use_mutex) {
    std::cout << "=================================================\n";
    std::cout << " M:N Scheduler Complex Load Test\n";
    std::cout << "=================================================\n";
    std::cout << "OS Workers    : " << workers << "\n";
    std::cout << "HIGH Threads  : " << high << "\n";
    std::cout << "NORMAL Threads: " << normal << "\n";
    std::cout << "LOW Threads   : " << low << "\n";
    std::cout << "Mode          : " << (use_mutex ? "GreenMutex Synchronization" : "Pure Context Switching") << "\n";
    std::cout << "=================================================\n\n";

    complex_counter = 0;
    non_atomic_counter = 0;

    auto task = use_mutex ? complex_task_mutex : complex_task_no_mutex;

    for (int i = 0; i < high; ++i) Scheduler::spawn(task, Priority::HIGH);
    for (int i = 0; i < normal; ++i) Scheduler::spawn(task, Priority::NORMAL);
    for (int i = 0; i < low; ++i) Scheduler::spawn(task, Priority::LOW);

    auto start_time = std::chrono::high_resolution_clock::now();

    Scheduler::start_workers(workers);
    Scheduler::stop_workers();

    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> duration = end_time - start_time;

    int total_threads = high + normal + low;
    int expected_increments = total_threads * 100;

    std::cout << "[Result] Execution Time: " << duration.count() << " ms\n";
    if (use_mutex) {
        std::cout << "[Result] Shared Counter: " << non_atomic_counter << " / " << expected_increments;
        std::cout << (non_atomic_counter == expected_increments ? " (SUCCESS)\n" : " (FAILURE)\n");
    } else {
        std::cout << "[Result] Shared Counter: " << complex_counter.load() << " / " << expected_increments;
        std::cout << (complex_counter.load() == expected_increments ? " (SUCCESS)\n" : " (FAILURE)\n");
    }
    std::cout << "=================================================\n";
}

// ============================================================================
// CLI Parser
// ============================================================================

void print_usage(const char* prog_name) {
    std::cout << "Usage: " << prog_name << " [OPTIONS]\n\n"
              << "Options:\n"
              << "  --demo            Run the interactive visual demonstration\n"
              << "  --workers <N>     Number of physical OS worker threads (Default: Hardware Concurrency)\n"
              << "  --high <N>        Number of HIGH priority threads to spawn (Default: 0)\n"
              << "  --normal <N>      Number of NORMAL priority threads to spawn (Default: 0)\n"
              << "  --low <N>         Number of LOW priority threads to spawn (Default: 0)\n"
              << "  --mutex           Force all threads to contend for a single GreenMutex\n"
              << "  --help, -h        Print this help message\n";
}

int main(int argc, char* argv[]) {
    bool use_demo = false;
    int workers = std::thread::hardware_concurrency();
    if (workers == 0) workers = 4; // Fallback
    
    int high = 0;
    int normal = 0;
    int low = 0;
    bool use_mutex = false;

    if (argc == 1) {
        use_demo = true;
    }

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--demo") {
            use_demo = true;
        } else if (arg == "--workers" && i + 1 < argc) {
            workers = std::stoi(argv[++i]);
        } else if (arg == "--high" && i + 1 < argc) {
            high = std::stoi(argv[++i]);
        } else if (arg == "--normal" && i + 1 < argc) {
            normal = std::stoi(argv[++i]);
        } else if (arg == "--low" && i + 1 < argc) {
            low = std::stoi(argv[++i]);
        } else if (arg == "--mutex") {
            use_mutex = true;
        } else if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            return 0;
        } else {
            std::cerr << "Unknown argument: " << arg << "\n";
            print_usage(argv[0]);
            return 1;
        }
    }

    if (use_demo) {
        run_simple_demo();
    } else {
        if (high == 0 && normal == 0 && low == 0) {
            std::cerr << "Error: You must specify at least one thread to run (--high, --normal, or --low).\n\n";
            print_usage(argv[0]);
            return 1;
        }
        run_complex_demo(workers, high, normal, low, use_mutex);
    }

    return 0;
}
