/* sem_unlink - POSIX.1-2024, <semaphore.h> */
#include "px_semaphore.h"
#include <semaphore.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <unistd.h>
#include "../pthread/futex.h"
#include "named.h"

int px_sem_unlink(const char *name)
{
    char path[PX_SEM_PATH];

    return px_sem_path(name, path) != 0 ? -1 : unlink(path);
}
