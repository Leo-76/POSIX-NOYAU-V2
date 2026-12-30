/* pututxline - POSIX.1-2024, <utmpx.h> */
#include "px_utmpx.h"
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <utmpx.h>
#include "state.h"

/* Replaces the matching record, or appends one. Needs write access. */
struct utmpx *px_pututxline(const struct utmpx *u)
{
    static struct utmpx stored;
    struct flock lock = {.l_type = F_WRLCK, .l_whence = SEEK_SET};
    struct utmpx e;
    off_t at = 0;
    int fd = open(px_utmpx_path, O_RDWR | O_CLOEXEC), ok;

    if (fd < 0)
        return NULL;
    stored = *u;
    if (fcntl(fd, F_SETLKW, &lock) != 0) {
        close(fd);
        return NULL;
    }
    while (pread(fd, &e, sizeof e, at) == sizeof e && !px_utmpx_matches(&e, &stored))
        at += sizeof e;
    ok = pwrite(fd, &stored, sizeof stored, at) == sizeof stored;
    close(fd);                              /* releases the lock */
    return ok ? &stored : NULL;
}
