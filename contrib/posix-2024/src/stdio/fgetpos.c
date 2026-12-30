/* fgetpos - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

/* The position is kept as an off_t in the caller's array. */
int px_fgetpos(px_FILE *restrict f, off_t *restrict pos)
{
    *pos = px_ftello(f);
    return *pos < 0 ? -1 : 0;
}
