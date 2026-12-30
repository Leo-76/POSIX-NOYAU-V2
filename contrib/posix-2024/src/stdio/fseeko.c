/* fseeko - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_fseeko(px_FILE *f, off_t off, int whence)
{
    int result;

    px_flockfile(f);
    result = px_io_seek(f, off, whence);
    px_funlockfile(f);
    return result;
}
