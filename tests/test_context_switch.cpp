#include "thread_control_block.hpp"
#include <gtest/gtest.h>

using namespace mn_scheduler;

// Globals used to verify context switch execution order
static int execution_flag = 0;
static ucontext_t main_context;

// Mock execution routine to be run inside the TCB context
void mock_routine() {
  execution_flag = 1;
  // When this function returns, it will automatically jump to uc_link (which we
  // set to main_context)
}

TEST(Phase2Test, StandaloneContextSwitch) {
  execution_flag = 0;

  // Create the TCB and link it back to the main context
  ThreadControlBlock tcb(mock_routine, &main_context);

  // Swap from the main context to the TCB context
  // This will save the current state into main_context, and load the state from
  // tcb
  swapcontext(&main_context, tcb.get_context());

  // We should return here after mock_routine finishes and returns via uc_link
  ASSERT_EQ(execution_flag, 1)
      << "The mock_routine did not execute properly during the context switch.";
}
