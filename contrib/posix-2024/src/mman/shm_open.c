/* shm_open - POSIX.1-2024, <sys/mman.h> */
#include "px_mman.h"
#include <sys/mman.h>
#include <errno.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <fcntl.h>
#include "shmname.h"

int px_shm_open(const char *name, int flags, mode_t mode)
{
    char path[PX_SHM_PATH];

    if (px_shm_path(name, path) != 0)
        return -1;
    return open(path, flags | O_NOFOLLOW | O_CLOEXEC, mode);
}
