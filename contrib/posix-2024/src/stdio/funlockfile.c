/* funlockfile - POSIX.1-2024, <stdio.h> */
#include "px_stdio.h"
#include <stdio.h>
#include <errno.h>
#include "internal.h"

void px_funlockfile(px_FILE *f)
{
    pthread_mutex_unlock(&f->lock);
}
