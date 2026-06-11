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

# --- Main Library/Executable ---
# For now, we compile an executable, but later this might be a static library linked to a runner
add_executable(scheduler src/main.cpp)

# --- Test Executable ---
enable_testing()

add_executable(scheduler_tests
    tests/test_main.cpp
)

target_link_libraries(scheduler_tests
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(scheduler_tests)
