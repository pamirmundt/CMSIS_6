// From CMSIS/RTOS2: cc -ITest/Include -IInclude -I../Core/Include/a-profile Test/gtim_enable.c -o gtim_enable
#include <assert.h>
#include "../Source/os_tick_gtim.c"

static void tick_handler(void) {}

int main(void) {
  assert(OS_Tick_Setup(1000U, tick_handler) == 0);
  assert((timer_control & 1U) == 0U);

  OS_Tick_Enable();
  assert((timer_control & 1U) == 1U);

  // A pending tick must survive a disable/enable cycle.
  irq_pending = 1U;
  OS_Tick_Disable();
  assert((timer_control & 1U) == 0U);
  assert(irq_pending == 0U);
  OS_Tick_Enable();
  assert((timer_control & 1U) == 1U);
  assert(irq_pending == 1U);

  // Reconfiguring an active timer must also leave it stopped.
  assert(OS_Tick_Setup(2000U, tick_handler) == 0);
  assert((timer_control & 1U) == 0U);
  return 0;
}
