/* rename - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include "internal.h"

int px_rename(const char *from, const char *to)
{
    return px_renameat(AT_FDCWD, from, AT_FDCWD, to);
}
