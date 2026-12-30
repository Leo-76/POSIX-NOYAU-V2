/* puts - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_puts(const char *s)
{
    int result;

    px_flockfile(px_stdout);
    result = px_fputs(s, px_stdout) == 0 && px_putc_unlocked('\n', px_stdout) != EOF ? 0 : EOF;
    px_funlockfile(px_stdout);
    return result;
}
