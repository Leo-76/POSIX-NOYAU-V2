/* poll - POSIX.1-2024, <poll.h> */
#include "px_poll.h"
#include <poll.h>
#include <signal.h>
#include <stddef.h>
#include <time.h>
#include <unistd.h>
#include <sys/syscall.h>

int px_poll(struct pollfd fds[], nfds_t n, int timeout)
{
    struct timespec t = {timeout / 1000, (long)(timeout % 1000) * 1000000L};

    return px_ppoll(fds, n, timeout < 0 ? NULL : &t, NULL);
}
