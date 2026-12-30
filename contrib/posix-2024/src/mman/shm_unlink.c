/* shm_unlink - POSIX.1-2024, <sys/mman.h> */
#include "px_mman.h"
#include <sys/mman.h>
#include <errno.h>
#include <unistd.h>
#include <sys/syscall.h>
#include "shmname.h"

int px_shm_unlink(const char *name)
{
    char path[PX_SHM_PATH];

    return px_shm_path(name, path) != 0 ? -1 : unlink(path);
}
