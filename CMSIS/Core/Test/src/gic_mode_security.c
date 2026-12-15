// SPDX-License-Identifier: Apache-2.0
// Native register model for the GICv1/v2 mode API.
// REQUIRES: gcc, cortex-a9, !fpu
// RUN: cc -std=c11 -Wall -Wextra -Werror -I%S/../../Include/a-profile -I%S/../../Source %s -o %t && %t

#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef enum { SGI0_IRQn = 0, Last_IRQn = 1019 } IRQn_Type;
#define __GIC_PRESENT 1U
#define __STATIC_INLINE static inline
#define __WEAK
#define __DSB() ((void)0)
#define __IOM volatile
#define __IM volatile
#define __OM volatile
#define RESERVED(n, type) type reserved##n;

static inline void *dist_base(void);
static inline void *cpu_base(void);
#define GIC_DISTRIBUTOR_BASE dist_base()
#define GIC_INTERFACE_BASE cpu_base()
#define CMSIS_device_header "gicv2.h"
#include "irq_ctrl_gic.c"

static GICDistributor_Type dist;
static GICInterface_Type cpu;
static inline void *dist_base(void) { return &dist; }
static inline void *cpu_base(void) { return &cpu; }

static unsigned int checks, failures;
#define CHECK(expr) do { ++checks; if (!(expr)) { ++failures; } } while (0)

static void check_mode(uint32_t id, uint32_t extensions, uint32_t initial_group,
                       uint32_t secure, uint32_t trigger, uint32_t target) {
  const uint32_t reg = id / 32U;
  const uint32_t bit = 1U << (id % 32U);
  const uint32_t mode = trigger | target |
                        (secure ? IRQ_MODE_DOMAIN_SECURE : IRQ_MODE_DOMAIN_NONSECURE);
  memset(&dist, 0xA5, sizeof(dist));
  dist.TYPER = (7U << 5U) | (extensions ? (1U << 10U) : 0U);
  dist.IGROUPR[reg] = (dist.IGROUPR[reg] & ~bit) | (initial_group ? bit : 0U);
  GICDistributor_Type before;
  memcpy(&before, &dist, sizeof(before));

  // Query the hardware state before asking to change it.
  const uint32_t initial_domain = (extensions && !initial_group) ?
                                  IRQ_MODE_DOMAIN_SECURE : IRQ_MODE_DOMAIN_NONSECURE;
  CHECK((IRQ_GetMode((IRQn_ID_t)id) & IRQ_MODE_DOMAIN_Msk) == initial_domain);

  const int32_t status = IRQ_SetMode((IRQn_ID_t)id, mode);
  if (!extensions && secure) {
    CHECK(status == -1);
    CHECK(memcmp(&before, &dist, sizeof(before)) == 0);
    return;
  }

  CHECK(status == 0);
  CHECK(GIC_GetConfiguration((IRQn_Type)id) ==
        ((trigger == IRQ_MODE_TRIG_EDGE) ? 2U : 0U));
  CHECK(GIC_GetTarget((IRQn_Type)id) ==
        ((target == IRQ_MODE_CPU_ALL) ? 0xFFU : (target >> IRQ_MODE_CPU_Pos)));
  CHECK((IRQ_GetMode((IRQn_ID_t)id) & IRQ_MODE_DOMAIN_Msk) ==
        (mode & IRQ_MODE_DOMAIN_Msk));
  if (extensions) {
    CHECK(GIC_GetGroup((IRQn_Type)id) == (secure ? 0U : 1U));
    CHECK((dist.IGROUPR[reg] & ~bit) == (before.IGROUPR[reg] & ~bit));
  } else {
    // An implementation without Security Extensions has no group to program.
    CHECK(dist.IGROUPR[reg] == before.IGROUPR[reg]);
  }
  for (uint32_t i = 0; i < 32U; ++i) {
    CHECK((i == reg) || (dist.IGROUPR[i] == before.IGROUPR[i]));
  }
}

int main(void) {
  const uint32_t ids[] = {0U, 15U, 16U, 29U, 31U, 32U, 63U, 93U, 127U, 511U, 1019U};
  const uint32_t targets[] = {IRQ_MODE_CPU_ALL, IRQ_MODE_CPU_0, IRQ_MODE_CPU_7};
  for (unsigned int i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i) {
    for (uint32_t ext = 0; ext < 2U; ++ext) {
      for (uint32_t group = 0; group < 2U; ++group) {
        for (uint32_t secure = 0; secure < 2U; ++secure) {
          for (uint32_t edge = 0; edge < 2U; ++edge) {
            for (unsigned int t = 0; t < sizeof(targets) / sizeof(targets[0]); ++t) {
              check_mode(ids[i], ext, group, secure,
                         edge ? IRQ_MODE_TRIG_EDGE : IRQ_MODE_TRIG_LEVEL, targets[t]);
            }
          }
        }
      }
    }
  }
  const IRQn_ID_t invalid[] = {-1, 1020, 1023};
  for (unsigned int i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
    GICDistributor_Type before;
    memcpy(&before, &dist, sizeof(before));
    CHECK(IRQ_SetMode(invalid[i], IRQ_MODE_DOMAIN_NONSECURE) == -1);
    CHECK(IRQ_GetMode(invalid[i]) == IRQ_MODE_ERROR);
    CHECK(memcmp(&before, &dist, sizeof(before)) == 0);
  }
  printf("%u of %u GIC mode checks failed\n", failures, checks);
  return failures != 0U;
}
