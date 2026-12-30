/* assert - POSIX.1-2024, <assert.h> */
#include <stdio.h>
#include <stdlib.h>
#include "px_assert.h"

_Noreturn void px_assert_fail(const char *expr, const char *file, int line, const char *func)
{
    fprintf(stderr, "%s:%d: %s: Assertion `%s' failed.\n", file, line, func, expr);
    fflush(stderr);
    abort();
}
