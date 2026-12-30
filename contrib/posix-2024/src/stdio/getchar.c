/* getchar - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_getchar(void)
{
    return px_fgetc(px_stdin);
}
