/* Copyright 2026 Christopher Bazley
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * History:
 * CJB: 14-Dec-26: Allow tests to select a larger non-overlapping heap.
 */
#include <stdio.h>
#include <stdlib.h>

/* Default to a 4 KiB heap above the simulator interface. */
#ifndef CBUTIL_SDCC_HEAP_START
#define CBUTIL_SDCC_HEAP_START 0xe000
#endif
#ifndef CBUTIL_SDCC_HEAP_END
#define CBUTIL_SDCC_HEAP_END 0xf000
#endif
unsigned char __at (CBUTIL_SDCC_HEAP_START)
    __sdcc_heap[CBUTIL_SDCC_HEAP_END - CBUTIL_SDCC_HEAP_START];
unsigned char __at (CBUTIL_SDCC_HEAP_END) __sdcc_heap_end;

/* uCsim interface configured by the CTest runner. */
volatile unsigned char __at (0xdf00) simif;

int putchar(int c)
{
  simif = 'w';
  simif = (unsigned char)c;
  return (unsigned char)c;
}

_Noreturn static void stop(void)
{
  simif = 's';
  for (;;) {}
}

_Noreturn void abort(void)
{
  puts("CBUTIL TEST ABORT");
  stop();
}

/* Stop immediately on failure; a simulator exit alone is not a test pass. */
_Noreturn void cbutil_sdcc_assert(unsigned int line)
{
  printf("ASSERT FAIL at line %u\n", line);
  stop();
}

void TEST_FUNCTION(void);
void __sdcc_heap_init(void);

int main(void)
{
  /* Our fixed-address heap replaces the library heap and its startup hook. */
  __sdcc_heap_init();
  TEST_FUNCTION();
  puts("CBUTIL TEST PASS");
  stop();
  return 0;
}
