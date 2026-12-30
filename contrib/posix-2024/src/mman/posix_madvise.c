/* posix_madvise - POSIX.1-2024, <sys/mman.h> */
#include "px_mman.h"
#include <sys/mman.h>
#include <errno.h>
#include <unistd.h>
#include <sys/syscall.h>

/* Returns an error number. DONTNEED is ignored: Linux would discard the data. */
int px_posix_madvise(void *addr, size_t len, int advice)
{
    int saved = errno, err;

    if (advice < POSIX_MADV_NORMAL || advice > POSIX_MADV_DONTNEED)
        return EINVAL;
    if (advice == POSIX_MADV_DONTNEED)
        return 0;
    err = syscall(SYS_madvise, addr, len, advice) == 0 ? 0 : errno;
    errno = saved;
    return err;
}
