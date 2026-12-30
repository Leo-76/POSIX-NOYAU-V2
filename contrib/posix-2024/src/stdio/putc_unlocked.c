/* putc_unlocked - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_putc_unlocked(int c, px_FILE *f)
{
    unsigned char byte = (unsigned char)c;

    return px_io_write(f, &byte, 1) == 1 ? byte : EOF;
}
