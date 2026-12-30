/* <poll.h>; every function is prefixed with px_. */
#ifndef PX_POLL_H
#define PX_POLL_H

#include <poll.h>
#include <signal.h>
#include <time.h>

int px_poll(struct pollfd fds[], nfds_t n, int timeout);
int px_ppoll(struct pollfd fds[], nfds_t n, const struct timespec *restrict timeout, const sigset_t *restrict mask);

#endif
