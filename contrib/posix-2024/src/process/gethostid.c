/* gethostid - POSIX.1-2024, <unistd.h> */
#include "px_process.h"
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>

long px_gethostid(void)
{
    int fd = open("/etc/hostid", O_RDONLY | O_CLOEXEC), saved = errno;
    int32_t id = 0;

    if (fd >= 0) {
        if (read(fd, &id, sizeof id) != sizeof id)
            id = 0;
        close(fd);
    }
    errno = saved;
    return id;
}
