/* endgrent - POSIX.1-2024, <grp.h> */
#include "px_grp.h"
#include <grp.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "parse.h"
#include "iter.h"

void px_endgrent(void)
{
    if (px_gr_iter != NULL)
        fclose(px_gr_iter);
    px_gr_iter = NULL;
}
