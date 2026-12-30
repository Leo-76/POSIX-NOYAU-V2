/* <devctl.h>; every function is prefixed with px_. */
#ifndef PX_DEVCTL_H
#define PX_DEVCTL_H

#include <stddef.h>

int px_posix_devctl(int fd, int command, void *restrict data, size_t size, int *restrict info);

#endif
