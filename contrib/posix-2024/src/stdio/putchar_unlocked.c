/* putchar_unlocked - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_putchar_unlocked(int c)
{
    return px_putc_unlocked(c, px_stdout);
}
