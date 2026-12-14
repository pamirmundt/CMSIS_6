// SPDX-License-Identifier: Apache-2.0
// AArch32 physical timer model. The counter runs independently of ENABLE.
#ifndef GTIM_DEVICE_H
#define GTIM_DEVICE_H

#include <stdint.h>

#define SecurePhyTimer_IRQn 29

typedef union {
  struct {
    uint32_t ENABLE : 1;
    uint32_t IMASK : 1;
    uint32_t ISTATUS : 1;
    uint32_t reserved : 29;
  } b;
  uint32_t w;
} CNTP_CTL_Type;

extern uint64_t counter, compare;
extern uint32_t control, frequency;

static inline void PL1_SetCounterFrequency(uint32_t hz) { frequency = hz; }
static inline void PL1_SetControl(uint32_t value) { control = value & 3U; }
static inline uint32_t PL1_GetControl(void) {
  return control | (((control & 1U) && counter >= compare) ? 4U : 0U);
}
static inline uint64_t PL1_GetCurrentPhysicalValue(void) { return counter; }
static inline uint64_t PL1_GetPhysicalCompareValue(void) { return compare; }
static inline void PL1_SetPhysicalCompareValue(uint64_t value) { compare = value; }

// TVAL is a signed offset from the current counter, not an auto-reload value.
static inline void PL1_SetLoadValue(uint32_t value) { compare = counter + (int32_t)value; }
static inline uint32_t PL1_GetCurrentValue(void) { return (uint32_t)(compare - counter); }

#endif
