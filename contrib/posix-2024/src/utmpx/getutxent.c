/* getutxent - POSIX.1-2024, <utmpx.h> */
#include "px_utmpx.h"
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <utmpx.h>
#include "state.h"

const char *px_utmpx_path = "/var/run/utmp";
int px_utmpx_fd = -1;

struct utmpx *px_getutxent(void)
{
    static struct utmpx entry;

    if (px_utmpx_fd < 0)
        px_utmpx_fd = open(px_utmpx_path, O_RDONLY | O_CLOEXEC);
    if (px_utmpx_fd < 0 || read(px_utmpx_fd, &entry, sizeof entry) != sizeof entry)
        return NULL;
    return &entry;
}
