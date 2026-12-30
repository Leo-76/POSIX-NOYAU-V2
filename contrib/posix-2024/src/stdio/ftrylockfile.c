/* ftrylockfile - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

int px_ftrylockfile(px_FILE *f)
{
    return pthread_mutex_trylock(&f->lock);
}
