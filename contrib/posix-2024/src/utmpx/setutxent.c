/* setutxent - POSIX.1-2024, <utmpx.h> */
#include "px_utmpx.h"
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <utmpx.h>
#include "state.h"

void px_setutxent(void)
{
    if (px_utmpx_fd >= 0)
        lseek(px_utmpx_fd, 0, SEEK_SET);
}
