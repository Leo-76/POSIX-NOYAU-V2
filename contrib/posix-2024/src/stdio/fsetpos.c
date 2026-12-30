/* fsetpos - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_fsetpos(px_FILE *f, const off_t *pos)
{
    return px_fseeko(f, *pos, SEEK_SET);
}
