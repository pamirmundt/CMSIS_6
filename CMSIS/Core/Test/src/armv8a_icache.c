// SPDX-License-Identifier: Apache-2.0
// REQUIRES: clang, cortex-a53, !fpu
// RUN: %cc% --target=armv8a-none-eabi -mcpu=cortex-a53 -O2 -I%S/../../Include -c %s -o %t.a32.o && llvm-objdump -d %t.a32.o | FileCheck --check-prefixes=CHECK,A32 %s
// RUN: %cc% --target=aarch64-none-elf -mcpu=cortex-a53 -O2 -I%S/../../Include -c %s -o %t.a64.o && llvm-objdump -d %t.a64.o | FileCheck --check-prefixes=CHECK,A64 %s

#include <stdint.h>
#define __FPU_PRESENT 1U
#define __DSP_PRESENT 1U
#include "core_ca53.h"

void invalidate_icache(void) {
  // CHECK-LABEL: <invalidate_icache>:
  // CHECK: dsb sy
  // A32: mcr p15, #{{(0x)?0}}, {{r[0-9]+}}, c7, c5, #{{(0x)?0}}
  // A64: ic iallu
  // CHECK: dsb sy
  // CHECK: isb
  L1C_InvalidateICacheAll();
}
