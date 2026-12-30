/* feof - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_feof(px_FILE *f)
{
    return (f->flags & PX_F_EOF) != 0;
}
