/* getgrnam - POSIX.1-2024, <grp.h> */
#include "px_grp.h"
#include <grp.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "parse.h"

struct group *px_getgrnam(const char *name)
{
    return px_gr_static(name, 0);
}
