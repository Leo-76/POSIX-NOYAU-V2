/* <aio.h>; every function is prefixed with px_. */
#ifndef PX_AIO_H
#define PX_AIO_H

#include <aio.h>
#include <signal.h>
#include <time.h>

int px_aio_fsync(int op, struct aiocb *cb);
int px_aio_error(const struct aiocb *cb);
ssize_t px_aio_return(struct aiocb *cb);
int px_aio_cancel(int fd, struct aiocb *cb);
int px_aio_suspend(const struct aiocb *const list[], int count, const struct timespec *timeout);
int px_lio_listio(int mode, struct aiocb *restrict const list[restrict], int count, struct sigevent *restrict event);

int px_aio_read(struct aiocb *cb);
int px_aio_write(struct aiocb *cb);

#endif
