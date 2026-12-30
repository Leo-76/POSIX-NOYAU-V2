/* pthread_atfork - POSIX.1-2024, <unistd.h> */
#include "px_process.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include "atfork.h"

int px_pthread_atfork(void (*prepare)(void), void (*parent)(void), void (*child)(void))
{
    if (px_atfork_count == PX_ATFORK_MAX)
        return ENOMEM;
    px_atfork_list[px_atfork_count++] = (struct px_atfork){prepare, parent, child};
    return 0;
}
