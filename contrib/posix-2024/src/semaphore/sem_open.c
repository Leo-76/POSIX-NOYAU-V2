/* sem_open - POSIX.1-2024, <semaphore.h> */
#include "px_semaphore.h"
#include <semaphore.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../pthread/futex.h"
#include "named.h"

struct px_named *px_named_list;
pthread_mutex_t px_named_lock = PTHREAD_MUTEX_INITIALIZER;

/* Builds the file in full under a temporary name, then links it into place. */
static int create(const char *path, mode_t mode, unsigned value)
{
    char tmp[] = "/dev/shm/pxsemtmp.XXXXXX";
    px_sem_t initial;
    int fd = mkstemp(tmp), result = -1;

    if (fd < 0)
        return -1;
    px_sem_init(&initial, 1, value);
    mode_t mask = umask(0);
    umask(mask);
    if (fchmod(fd, mode & ~mask & 0777) == 0 && write(fd, &initial, sizeof initial) == sizeof initial)
        result = link(tmp, path);
    int saved = errno;
    unlink(tmp);
    close(fd);
    errno = saved;
    return result;
}

px_sem_t *px_sem_open(const char *name, int flags, ...)
{
    char path[PX_SEM_PATH];
    mode_t mode = 0;
    unsigned value = 0;
    struct stat st;
    struct px_named *n;
    px_sem_t *map;
    int fd, created = 0;

    if (px_sem_path(name, path) != 0)
        return SEM_FAILED_PX;
    if (flags & O_CREAT) {
        va_list ap;

        va_start(ap, flags);
        mode = va_arg(ap, mode_t);
        value = va_arg(ap, unsigned);
        va_end(ap);
        if (value > SEM_VALUE_MAX) {
            errno = EINVAL;
            return SEM_FAILED_PX;
        }
    }
    for (;;) {
        fd = open(path, O_RDWR | O_NOFOLLOW | O_CLOEXEC);
        if (fd >= 0) {
            if (!created && (flags & (O_CREAT | O_EXCL)) == (O_CREAT | O_EXCL)) {
                close(fd);
                errno = EEXIST;
                return SEM_FAILED_PX;
            }
            break;
        }
        if (errno != ENOENT || !(flags & O_CREAT))
            return SEM_FAILED_PX;
        if (create(path, mode, value) == 0)
            created = 1;
        else if (errno != EEXIST || (flags & O_EXCL))
            return SEM_FAILED_PX;
    }
    if (fstat(fd, &st) != 0 || st.st_size < (off_t)sizeof *map) {
        close(fd);
        errno = EINVAL;
        return SEM_FAILED_PX;
    }
    /* opening the same semaphore again returns the same address */
    pthread_mutex_lock(&px_named_lock);
    for (n = px_named_list; n != NULL; n = n->next)
        if (n->device == st.st_dev && n->inode == st.st_ino) {
            n->uses++;
            map = n->sem;
            goto done;
        }
    n = malloc(sizeof *n);
    map = n ? mmap(NULL, sizeof *map, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0) : MAP_FAILED;
    if (map == MAP_FAILED) {
        free(n);
        map = SEM_FAILED_PX;
        goto done;
    }
    *n = (struct px_named){map, st.st_dev, st.st_ino, 1, px_named_list};
    px_named_list = n;
done:
    pthread_mutex_unlock(&px_named_lock);
    close(fd);
    return map;
}
