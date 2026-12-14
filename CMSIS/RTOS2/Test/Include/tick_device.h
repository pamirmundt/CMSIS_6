// Minimal timer and interrupt controller model for OS tick setup tests.
#ifndef TICK_DEVICE_H
#define TICK_DEVICE_H

#include <stdint.h>
#include "irq_ctrl.h"

static uint32_t timer_control;
static uint32_t timer_load;
static uint32_t irq_pending;

#define IRQ_Disable(n)          ((void)(n))
#define IRQ_Enable(n)           ((void)(n))
#define IRQ_ClearPending(n)     ((void)(irq_pending = 0U))
#define IRQ_SetPending(n)       ((void)(irq_pending = 1U))
#define IRQ_GetPending(n)       (irq_pending)
#define IRQ_SetPriority(n, p)   ((void)(p))
#define IRQ_GetPriority(n)      (0xF8U)
#define IRQ_SetMode(n, m)       ((void)(m))
#define IRQ_SetHandler(n, h)    ((void)(h))

#define SecurePhyTimer_IRQn         29
#define PL1_SetCounterFrequency(v)  ((void)(v))
#define PL1_SetControl(v)           ((void)(timer_control = (v)))
#define PL1_GetControl()            (timer_control)
#define PL1_SetLoadValue(v)         ((void)(timer_load = (v)))
#define PL1_GetCurrentValue()       (timer_load)

typedef union {
  uint32_t w;
  struct {
    uint32_t ENABLE:1;
    uint32_t IMASK:1;
    uint32_t ISTATUS:1;
  } b;
} CNTP_CTL_Type;

#endif
