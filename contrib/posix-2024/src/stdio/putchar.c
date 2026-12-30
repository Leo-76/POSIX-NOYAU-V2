/* putchar - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_putchar(int c)
{
    return px_fputc(c, px_stdout);
}
