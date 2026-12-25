#ifndef SYLIBC_ASSERT_H
#define SYLIBC_ASSERT_H

void __sylibc_assert_fail(const char *expr, const char *file, int line)
    __attribute__((noreturn));

#ifdef NDEBUG
#define assert(expr) ((void)0)
#else
#define assert(expr) \
    ((expr) ? (void)0 : __sylibc_assert_fail(#expr, __FILE__, __LINE__))
#endif

#endif
