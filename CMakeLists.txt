cmake_minimum_required(VERSION 3.14)
project(mn_thread_scheduler VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Strict warning flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Werror -pedantic -Wno-unused-parameter")

# --- Google Test setup via FetchContent (Official Google Repo) ---
include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.14.0
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# --- Include Directories ---
include_directories(include)

# --- Core Library ---
find_package(Threads REQUIRED)

add_library(scheduler_core STATIC
    src/thread_control_block.cpp
    src/scheduler.cpp
    src/green_mutex.cpp
)
target_include_directories(scheduler_core PUBLIC include)
target_link_libraries(scheduler_core PUBLIC Threads::Threads)

# --- Main Executable ---
add_executable(scheduler src/main.cpp)
target_link_libraries(scheduler PRIVATE scheduler_core)

# --- Test Executable ---
enable_testing()

add_executable(scheduler_tests
    tests/test_main.cpp
    tests/test_context_switch.cpp
    tests/test_scheduler.cpp
    tests/test_mn_multiplexing.cpp
    tests/test_green_mutex.cpp
)

target_link_libraries(scheduler_tests
    GTest::gtest_main
    scheduler_core
)

include(GoogleTest)
gtest_discover_tests(scheduler_tests)
