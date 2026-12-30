/* fputs - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include "internal.h"

int px_fputs(const char *restrict s, px_FILE *restrict f)
{
    size_t n = strlen(s), done;

    px_flockfile(f);
    done = px_io_write(f, s, n);
    px_funlockfile(f);
    return done == n ? 0 : EOF;
}
