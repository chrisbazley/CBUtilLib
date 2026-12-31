/* Compact assertion reporting for the SDCC Z80 tests. */
#ifndef CBUTIL_SDCC_COMPAT_H
#define CBUTIL_SDCC_COMPAT_H
#include <assert.h>
_Noreturn void cbutil_sdcc_assert(unsigned int line);
/* runtime.c also supplies abort for freestanding test builds. */
_Noreturn void abort(void);
/* Keep assertion reporting compact without changing the meaning of NDEBUG.
 * Test translation units undefine NDEBUG before this forced include. */
#undef assert
#ifdef NDEBUG
#define assert(...) ((void)0)
#else
#define assert(...) ((__VA_ARGS__) ? (void)0 : cbutil_sdcc_assert(__LINE__))
#endif
#endif
