/* getgrgid - POSIX.1-2024, <grp.h> */
#include "px_grp.h"
#include <grp.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "parse.h"

struct group *px_getgrgid(gid_t id)
{
    return px_gr_static(NULL, id);
}
