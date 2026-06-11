#include <iostream>
// Include our strict memory safety enforcer.
// NOTE: Google Test internally uses `new` during its initialization phase,
// so if we include memory_safety.hpp globally, Google Test might fail to compile.
// We will test memory_safety.hpp in a more isolated manner, but let's include it 
// in our main program source files instead of the test runner file to avoid breaking gtest.

int main() {
    std::cout << "M:N Thread Scheduler - Phase 1 Foundation Check" << std::endl;
    return 0;
}
