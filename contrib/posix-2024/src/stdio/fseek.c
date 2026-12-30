/* fseek - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_fseek(px_FILE *f, long off, int whence)
{
    return px_fseeko(f, off, whence);
}
