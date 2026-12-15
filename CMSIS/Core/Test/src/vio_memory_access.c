// SPDX-License-Identifier: Apache-2.0
// REQUIRES: gcc, cortex-a9, !fpu
// RUN: cc -std=c11 -Wall -Wextra -Werror -O0 -I%S/Inputs/vio -I%S/../../../Driver/VIO/Include %s -o %t && python3 %S/Inputs/vio/observe_input.py %t
// RUN: cc -std=c11 -Wall -Wextra -Werror -O2 -I%S/Inputs/vio -I%S/../../../Driver/VIO/Include %s -o %t && python3 %S/Inputs/vio/observe_input.py %t
// RUN: cc -std=c11 -Wall -Wextra -Werror -O0 -DTEST_VIO_TEMPLATE -I%S/Inputs/vio -I%S/../../../Driver/VIO/Include %s -o %t && python3 %S/Inputs/vio/observe_input.py %t
// RUN: cc -std=c11 -Wall -Wextra -Werror -O2 -DTEST_VIO_TEMPLATE -I%S/Inputs/vio -I%S/../../../Driver/VIO/Include %s -o %t && python3 %S/Inputs/vio/observe_input.py %t

#include <stdio.h>
#include <string.h>
#ifdef TEST_VIO_TEMPLATE
#include "../../../Driver/VIO/Source/vio.c"
#else
#include "../../../Driver/VIO/Source/vio_memory.c"
#endif

static int functional(void) {
  vioSetSignal(UINT32_MAX, UINT32_MAX);
  for (uint32_t i = 0; i < VIO_VALUE_NUM; ++i) {
    vioSetValue(i, -1);
  }
  vioInit();
  if (vioGetSignal(UINT32_MAX) != 0U || vioSignalOut != 0U) {
    return 1;
  }
  for (uint32_t i = 0; i < VIO_VALUE_NUM; ++i) {
    if (vioGetValue(i) != 0) {
      return 1;
    }
    vioSetValue(i, -(int32_t)(i + 1U));
    if (vioGetValue(i) != -(int32_t)(i + 1U)) {
      return 1;
    }
  }
  vioSetValue(UINT32_MAX, 123);
  if (vioGetValue(UINT32_MAX) != 0 || vioGetValue(VIO_VALUE_NUM) != 0) {
    return 1;
  }
  vioSetSignal(UINT32_MAX, 0xA5A5A5A5U);
  vioSetSignal(0xFF00U, 0x1200U);
  vioSignalIn = 0x12345678U;
  return vioSignalOut != 0xA5A512A5U || vioGetSignal(0xFF00U) != 0x5600U;
}

int main(int argc, char **argv) {
  if (argc == 1) {
    return functional();
  }
  vioInit();
  if (strcmp(argv[1], "signal") == 0) {
    printf("%p\n", (void *)&vioSignalIn);
    fflush(stdout);
    // The debugger can change the memory while the application is polling.
    while (vioGetSignal(1U) == 0U) {}
  } else {
    printf("%p\n", (void *)&vioValue[0]);
    fflush(stdout);
    while (vioGetValue(0U) == 0) {}
  }
  puts("updated");
  return 0;
}
