// SPDX-License-Identifier: Apache-2.0
// Native SysTick register model, run once for each priority register layout.
// REQUIRES: gcc, cortex-m3
// RUN: cc -std=c11 -D__ARM_ARCH_7M__=1 -I%S/../../../RTOS2/Include -I%S/../../../RTOS2/Source %s -o %t.main && %t.main
// RUN: cc -std=c11 -D__ARM_ARCH_8M_BASE__=1 -I%S/../../../RTOS2/Include -I%S/../../../RTOS2/Source %s -o %t.base && %t.base

#include <stdint.h>
#include <stdio.h>

#define CMSIS_device_header <stdint.h>
#define __WEAK
#define SysTick_IRQn (-1)
#define SysTick_CTRL_ENABLE_Msk    (1U << 0)
#define SysTick_CTRL_TICKINT_Msk   (1U << 1)
#define SysTick_CTRL_CLKSOURCE_Msk (1U << 2)
#define SCB_ICSR_PENDSTSET_Pos     26U
#define SCB_ICSR_PENDSTSET_Msk     (1U << SCB_ICSR_PENDSTSET_Pos)
#define SCB_ICSR_PENDSTCLR_Msk     (1U << 25)
#define SCB_ICSR_PENDSVSET_Msk     (1U << 28)
#if defined(__ARM_ARCH_8M_BASE__)
#define SCB_ICSR_STTNS_Msk         (1U << 24)
#endif

static uint32_t SystemCoreClock = 48000000U;
static struct { volatile uint32_t CTRL, LOAD, VAL; } timer;
static struct {
  volatile uint32_t ICSR;
#if defined(__ARM_ARCH_8M_BASE__)
  volatile uint32_t SHPR[2];
#else
  volatile uint8_t SHPR[12];
#endif
} scb;
#define SysTick (&timer)
#define SCB     (&scb)

#include "os_systick.c"

static unsigned int check_handover(uint32_t target) {
  const uint32_t pending = target | SCB_ICSR_PENDSVSET_Msk | SCB_ICSR_PENDSTSET_Msk;
  unsigned int failures = 0;

  // The previous timebase has a tick pending while interrupts are masked.
  timer.CTRL = SysTick_CTRL_ENABLE_Msk | SysTick_CTRL_TICKINT_Msk;
  timer.LOAD = 999U;
  timer.VAL = 42U;
  scb.ICSR = pending;
  failures += OS_Tick_Setup(0U, NULL) != -1;
  failures += scb.ICSR != pending || timer.VAL != 42U;
  failures += OS_Tick_Setup(1U, NULL) != -1;  // Reload exceeds 24 bits.
  failures += scb.ICSR != pending || timer.LOAD != 999U;

  failures += OS_Tick_Setup(1000U, NULL) != 0;
  failures += timer.LOAD != 47999U || timer.VAL != 0U;
  failures += (timer.CTRL & SysTick_CTRL_ENABLE_Msk) != 0U;
  // Inspect the actual write. Replaying PENDSTSET with PENDSTCLR is invalid.
  if (scb.ICSR == (target | SCB_ICSR_PENDSTCLR_Msk)) {
    scb.ICSR = pending & ~SCB_ICSR_PENDSTSET_Msk;
  } else {
    ++failures;
  }
  OS_Tick_Enable();
  failures += OS_Tick_GetOverflow() != 0U;
  failures += (timer.CTRL & SysTick_CTRL_ENABLE_Msk) == 0U;

  // A normal disable/enable pair must still restore a pending tick once.
  scb.ICSR = pending;
  OS_Tick_Disable();
  failures += scb.ICSR != (target | SCB_ICSR_PENDSTCLR_Msk);
  scb.ICSR = target;
  OS_Tick_Enable();
  failures += scb.ICSR != (target | SCB_ICSR_PENDSTSET_Msk);
  scb.ICSR = target;
  OS_Tick_Enable();
  failures += OS_Tick_GetOverflow() != 0U;

  // A fresh setup also discards the tick saved by OS_Tick_Disable.
  scb.ICSR = pending;
  OS_Tick_Disable();
  scb.ICSR = target;
  failures += OS_Tick_Setup(2000U, NULL) != 0;
  OS_Tick_Enable();
  failures += OS_Tick_GetOverflow() != 0U;
  return failures;
}

int main(void) {
  unsigned int failures = check_handover(0U);
#if defined(SCB_ICSR_STTNS_Msk)
  failures += check_handover(SCB_ICSR_STTNS_Msk);
#endif
  printf("%u SysTick pending checks failed\n", failures);
  return failures != 0U;
}
