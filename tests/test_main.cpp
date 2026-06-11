#include <gtest/gtest.h>

// A simple test to verify Google Test and C++20 compiler settings are working.
TEST(Phase1Test, WorkingEnvironmentFunctional) { ASSERT_TRUE(true); }

// We do NOT include memory_safety.hpp here because GTest relies on dynamic
// allocation internally (like `new testing::Test`). Memory safety enforcement
// is targeted at the scheduler library code.
