/* <assert.h>: px_assert does nothing when NDEBUG is defined. */
#ifndef PX_ASSERT_H
#define PX_ASSERT_H

_Noreturn void px_assert_fail(const char *expr, const char *file, int line, const char *func);

#endif

#undef px_assert
#ifdef NDEBUG
#define px_assert(x) ((void)0)
#else
#define px_assert(x) ((x) ? (void)0 : px_assert_fail(#x, __FILE__, __LINE__, __func__))
#endif
