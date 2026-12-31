/* Test the compact assertion override with and without NDEBUG. */
#include <assert.h>

void assert_tests(void)
{
  volatile unsigned int evaluations = 0;
  assert(++evaluations == 1);

  /* Do not use assert to test assert: it may correctly do nothing. */
  if (evaluations != EXPECTED_ASSERT_EVALUATIONS)
    cbutil_sdcc_assert(__LINE__);
}
