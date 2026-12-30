/* ftello - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

off_t px_ftello(px_FILE *f)
{
    off_t pos;

    px_flockfile(f);
    pos = px_io_tell(f);
    px_funlockfile(f);
    return pos;
}
