// SPDX-License-Identifier: Apache-2.0
// From CMSIS/RTOS2, run this native regression test with
// cc -std=c11 -IInclude -I../Core/Include/a-profile -ITest/GTIM Source/os_tick_gtim.c Test/GTIM/gtim_test.c -o /tmp/gtim && /tmp/gtim

#include <stdio.h>
#include "gtim_device.h"
#include "os_tick.h"
#include "irq_ctrl.h"

uint64_t counter, compare;
uint32_t control, frequency;
static uint32_t ticks, trigger;
static IRQHandler_t tick_handler;

int32_t IRQ_Disable(IRQn_ID_t id) { (void)id; return 0; }
int32_t IRQ_Enable(IRQn_ID_t id) { (void)id; return 0; }
int32_t IRQ_ClearPending(IRQn_ID_t id) { (void)id; return 0; }
int32_t IRQ_SetPending(IRQn_ID_t id) { (void)id; return 0; }
uint32_t IRQ_GetPending(IRQn_ID_t id) { (void)id; return 0; }
uint32_t IRQ_GetPriority(IRQn_ID_t id) { (void)id; return 0xF8U; }
int32_t IRQ_SetPriority(IRQn_ID_t id, uint32_t value) {
  (void)id;
  (void)value;
  return 0;
}
int32_t IRQ_SetMode(IRQn_ID_t id, uint32_t mode) {
  (void)id;
  trigger = mode;
  return 0;
}
int32_t IRQ_SetHandler(IRQn_ID_t id, IRQHandler_t handler) {
  (void)id;
  tick_handler = handler;
  return 0;
}

static void tick(void) {
  OS_Tick_AcknowledgeIRQ();
  ++ticks;
}

// A pending tick is included once, even before the handler runs.
static uint32_t timestamp(void) {
  uint32_t count = OS_Tick_GetCount();
  uint32_t periods = ticks;
  if (OS_Tick_GetOverflow()) {
    count = OS_Tick_GetCount();
    ++periods;
  }
  return periods * OS_Tick_GetInterval() + count;
}

#define CHECK(expr) do { if (!(expr)) { \
  printf("line %d failed: %s\n", __LINE__, #expr); return 1; \
} } while (0)

static int start(uint32_t hz) {
  ticks = 0U;
  counter = UINT32_MAX - 50U; // Cross the low-word boundary on the first tick.
  CHECK(OS_Tick_Setup(hz, tick) == 0);
  OS_Tick_Enable();
  CHECK(tick_handler == tick && (control & 1U));
  CHECK(frequency == 100000000U && OS_Tick_GetInterval() == frequency / hz);
  return 0;
}

static int pending_tick(void) {
  CHECK(start(1000U) == 0);
  counter = compare - 100U;
  uint32_t before = timestamp();
  counter += 200U;
  CHECK(OS_Tick_GetOverflow() == 1U);
  CHECK(timestamp() - before == 200U);
  CHECK(OS_Tick_GetCount() == 100U);
  counter += 100U;
  tick_handler();
  counter += 100U;
  CHECK(!OS_Tick_GetOverflow() && timestamp() - before == 400U);
  return 0;
}

static int periodic(uint32_t hz) {
  CHECK(start(hz) == 0);
  uint32_t period = OS_Tick_GetInterval();
  uint64_t first = counter;
  for (uint32_t i = 1; i <= 1000U; ++i) {
    CHECK(compare == first + (uint64_t)i * period);
    counter = compare;
    CHECK(OS_Tick_GetOverflow() == 1U && OS_Tick_GetCount() == 0U);
    counter += (i * 137U) % period;
    tick_handler();
    CHECK(!OS_Tick_GetOverflow());
    CHECK(timestamp() == (uint32_t)(counter - first));
  }
  CHECK(compare == first + 1001ULL * period);
  return 0;
}

static int late_tick(void) {
  CHECK(start(1000U) == 0);
  uint32_t period = OS_Tick_GetInterval();
  counter = compare + 50000ULL * period + 42U;
  CHECK(OS_Tick_GetCount() == 42U);
  tick_handler();
  CHECK(compare == counter + period - 42U && !OS_Tick_GetOverflow());
  CHECK(trigger == IRQ_MODE_TRIG_LEVEL);
  return 0;
}

int main(void) {
  int failures = pending_tick();
  failures += periodic(1000U);
  failures += periodic(333U);
  failures += periodic(1U);
  failures += periodic(100000000U);
  failures += late_tick();
  failures += OS_Tick_Setup(0U, tick) != -1;
  failures += OS_Tick_Setup(100000001U, tick) != -1;
  printf("%d of 8 Generic Timer scenarios failed\n", failures);
  return failures != 0;
}
