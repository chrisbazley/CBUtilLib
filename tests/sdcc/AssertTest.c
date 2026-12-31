/* Test compact assertions and re-inclusion with changes to NDEBUG. */
#if EXPECTED_ASSERT_EVALUATIONS
#undef NDEBUG
#endif
#include <assert.h>
#if __STDC_VERSION__ < 202311L && !defined(static_assert)
#error static_assert must be available
#endif
static_assert(1, "static_assert is available");

void assert_tests(void)
{
  volatile unsigned int evaluations = 0;
  assert(++evaluations == 1);

  /* Do not use assert to test assert: it may correctly do nothing. */
  if (evaluations != EXPECTED_ASSERT_EVALUATIONS)
    cbutil_sdcc_assert(__LINE__);

#undef NDEBUG
#include <assert.h>
  int const marker = (assert(++evaluations == EXPECTED_ASSERT_EVALUATIONS + 1), 42);
  if (marker != 42)
    cbutil_sdcc_assert(__LINE__);
  if (evaluations != EXPECTED_ASSERT_EVALUATIONS + 1)
    cbutil_sdcc_assert(__LINE__);

#define NDEBUG
#include <assert.h>
#if __STDC_VERSION__ < 202311L && !defined(static_assert)
#error static_assert must remain available under NDEBUG
#endif
  static_assert(1, "static_assert remains available under NDEBUG");
  assert(++evaluations == 0);
  if (evaluations != EXPECTED_ASSERT_EVALUATIONS + 1)
    cbutil_sdcc_assert(__LINE__);
}
