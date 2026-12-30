/* getchar_unlocked - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_getchar_unlocked(void)
{
    return px_io_getc(px_stdin);
}
