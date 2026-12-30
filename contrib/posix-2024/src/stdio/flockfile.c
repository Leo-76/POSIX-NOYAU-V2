/* flockfile - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

void px_flockfile(px_FILE *f)
{
    pthread_mutex_lock(&f->lock);
}
