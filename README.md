# M:N Green Thread Scheduler

A high-performance, POSIX `ucontext`-based M:N multiplexing green thread scheduler written from scratch in C++20. This engine maps `N` user-space green threads across `M` physical OS worker threads (`std::thread`), utilizing multi-level priority queues, starvation-preventing priority aging, and a custom `GreenMutex` for lock-safe user-space synchronization without stalling the physical CPU cores.

## Testing

To run the complete automated Google Test suite (which rigorously tests the build pipeline, standalone context switches, priority aging, starvation prevention, M:N multi-core multiplexing, and heavy-contention user-space synchronization):

```bash
cmake -S . -B build
cmake --build build
./build/scheduler_tests
```

## Interactive Simple Demo

The simple demo is a highly visual, color-coded interactive demonstration showing exactly how physical OS workers dynamically pick up, swap, and execute green threads across priority levels.

```bash
./build/scheduler --demo
```

## Complex Demo (CLI Tool)

The engine can be executed as a complete CLI tool, allowing you to spawn massive concurrent workloads to stress-test the M:N scheduler under custom configurations.

```bash
./build/scheduler [OPTIONS]
```

### Available Flags:
* `--workers <N>`: Specify the number of underlying physical OS worker threads (defaults to your CPU's hardware concurrency limit).
* `--high <N>`: Specify how many HIGH priority green threads to spawn.
* `--normal <N>`: Specify how many NORMAL priority green threads to spawn.
* `--low <N>`: Specify how many LOW priority green threads to spawn.
* `--mutex`: If passed, all spawned threads will fiercely contend for a single `GreenMutex` to increment a shared counter. This demonstrates advanced "Post-Swap Unlocking" synchronization under heavy load without starving the OS threads. If omitted, the threads will simply yield context repeatedly to demonstrate pure switching throughput.
* `--help` / `-h`: Print the usage instructions.

### Example: Heavy Load Testing
Spawn 8 OS workers to multiplex 10 HIGH threads, 100 NORMAL threads, and 200 LOW threads, all contending for the exact same mutex:
```bash
./build/scheduler --workers 8 --high 10 --normal 100 --low 200 --mutex
```
