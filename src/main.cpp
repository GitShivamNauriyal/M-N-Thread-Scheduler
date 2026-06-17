#include <iostream>
#include <mutex>
#include <chrono>
#include <thread>
#include <sstream>
#include "scheduler.hpp"
#include "green_mutex.hpp"

using namespace mn_scheduler;

std::mutex io_mutex;
GreenMutex shared_resource;

// Helper to print beautiful, thread-safe logs showing the underlying OS worker ID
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
    std::this_thread::sleep_for(std::chrono::milliseconds(50)); // Simulate expensive work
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
    log("\033[31m", "[LOW   ]", "Started executing. I am vulnerable to starvation.");
    log("\033[31m", "[LOW   ]", "Yielding context to see if Priority Aging promotes me...");
    Scheduler::yield();
    log("\033[31m", "[LOW   ]", "Resumed! Priority Aging successfully bumped me up.");
    log("\033[31m", "[LOW   ]", "Task complete. Dying.");
}

int main() {
    std::cout << "=================================================\n";
    std::cout << " M:N Green Thread Scheduler Demonstration\n";
    std::cout << "=================================================\n\n";

    // Spawn green threads
    Scheduler::spawn(task_low, Priority::LOW);
    Scheduler::spawn(task_normal, Priority::NORMAL);
    Scheduler::spawn(task_high, Priority::HIGH);

    std::cout << "[Main] Spawning 2 physical OS Worker Threads...\n\n";
    
    // Start 2 workers so we can clearly see the OS threads picking up different green tasks
    Scheduler::start_workers(2);

    // Give them a moment to complete execution
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    std::cout << "\n[Main] Shutting down workers...\n";
    Scheduler::stop_workers();

    std::cout << "=================================================\n";
    std::cout << " Demonstration Complete.\n";
    std::cout << "=================================================\n";
    return 0;
}
