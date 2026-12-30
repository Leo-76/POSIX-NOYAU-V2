/* getgrgid_r - POSIX.1-2024, <grp.h> */
#include "px_grp.h"
#include <grp.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "parse.h"

int px_getgrgid_r(gid_t id, struct group *out, char *buf, size_t size, struct group **result)
{
    return px_gr_find(NULL, id, out, buf, size, result);
}
