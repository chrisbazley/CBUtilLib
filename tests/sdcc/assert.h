/* Compact SDCC simulator assertions.  Like ISO <assert.h>, this header
 * re-evaluates NDEBUG on every inclusion.  Only the declaration is guarded. */
#ifndef CBUTIL_SDCC_ASSERT_H
#define CBUTIL_SDCC_ASSERT_H
_Noreturn void cbutil_sdcc_assert(unsigned int line);
#endif

#undef assert
#ifdef NDEBUG
#define assert(...) ((void)0)
#else
#define assert(...) ((__VA_ARGS__) ? (void)0 : cbutil_sdcc_assert(__LINE__))
#endif

#if __STDC_VERSION__ < 202311L && !defined(static_assert)
#define static_assert _Static_assert
#endif
