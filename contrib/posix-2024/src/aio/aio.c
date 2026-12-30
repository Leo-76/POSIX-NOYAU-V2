/* <aio.h>: each request runs on its own thread, created with the C library's
 * pthread_create. A request that has started cannot be cancelled. */
#include <aio.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <unistd.h>
#include "px_aio.h"

enum op { OP_READ, OP_WRITE, OP_SYNC, OP_DSYNC };

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t finished;
static pthread_once_t once = PTHREAD_ONCE_INIT;

static void init(void)
{
    pthread_condattr_t a;

    pthread_condattr_init(&a);
    pthread_condattr_setclock(&a, CLOCK_MONOTONIC);
    pthread_cond_init(&finished, &a);
    pthread_condattr_destroy(&a);
}

struct group {                          /* a lio_listio batch */
    int left;
    struct sigevent event;
    int notify;
};

struct request {
    struct aiocb *cb;
    enum op op;
    struct group *group;
};

static void notify(const struct sigevent *e)
{
    if (e->sigev_notify == SIGEV_SIGNAL)
        sigqueue(getpid(), e->sigev_signo, e->sigev_value);
    else if (e->sigev_notify == SIGEV_THREAD && e->sigev_notify_function != NULL)
        e->sigev_notify_function(e->sigev_value);
}

static void *work(void *arg)
{
    struct request *r = arg;
    struct aiocb *cb = r->cb;
    struct sigevent event = cb->aio_sigevent;
    struct group *g = r->group;
    int fd = cb->aio_fildes, last = 0, error;
    ssize_t n = 0;

    switch (r->op) {
    case OP_READ:
        n = pread(fd, (void *)cb->aio_buf, cb->aio_nbytes, cb->aio_offset);
        if (n < 0 && errno == ESPIPE)
            n = read(fd, (void *)cb->aio_buf, cb->aio_nbytes);
        break;
    case OP_WRITE:
        if (fcntl(fd, F_GETFL) & O_APPEND)
            n = write(fd, (const void *)cb->aio_buf, cb->aio_nbytes);
        else
            n = pwrite(fd, (const void *)cb->aio_buf, cb->aio_nbytes, cb->aio_offset);
        if (n < 0 && errno == ESPIPE)
            n = write(fd, (const void *)cb->aio_buf, cb->aio_nbytes);
        break;
    case OP_SYNC:
        n = fsync(fd);
        break;
    case OP_DSYNC:
        n = fdatasync(fd);
        break;
    }
    error = n < 0 ? errno : 0;
    free(r);
    pthread_mutex_lock(&lock);
    cb->__return_value = n;
    __atomic_store_n(&cb->__error_code, error, __ATOMIC_RELEASE);
    /* cb may be reused by the caller from here on */
    if (g != NULL)
        last = --g->left == 0;
    pthread_cond_broadcast(&finished);
    pthread_mutex_unlock(&lock);
    notify(&event);
    if (last) {
        if (g->notify)
            notify(&g->event);
        free(g);
    }
    return NULL;
}

static int start(struct aiocb *cb, enum op op, struct group *g)
{
    struct request *r = malloc(sizeof *r);
    pthread_attr_t a;
    pthread_t thread;
    sigset_t all, old;
    int error;

    pthread_once(&once, init);
    if (r == NULL) {
        errno = EAGAIN;
        return -1;
    }
    *r = (struct request){cb, op, g};
    cb->__return_value = -1;
    cb->__error_code = EINPROGRESS;
    pthread_attr_init(&a);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    sigfillset(&all);
    pthread_sigmask(SIG_BLOCK, &all, &old);     /* signals go to the caller's threads */
    error = pthread_create(&thread, &a, work, r);
    pthread_sigmask(SIG_SETMASK, &old, NULL);
    pthread_attr_destroy(&a);
    if (error != 0) {
        free(r);
        cb->__error_code = error;
        errno = EAGAIN;
        return -1;
    }
    return 0;
}

int px_aio_read(struct aiocb *cb) { return start(cb, OP_READ, NULL); }
int px_aio_write(struct aiocb *cb) { return start(cb, OP_WRITE, NULL); }

int px_aio_fsync(int op, struct aiocb *cb)
{
    if (op != O_SYNC && op != O_DSYNC) {
        errno = EINVAL;
        return -1;
    }
    if (fcntl(cb->aio_fildes, F_GETFD) < 0)
        return -1;
    return start(cb, op == O_SYNC ? OP_SYNC : OP_DSYNC, NULL);
}

int px_aio_error(const struct aiocb *cb)
{
    return __atomic_load_n(&cb->__error_code, __ATOMIC_ACQUIRE);
}

ssize_t px_aio_return(struct aiocb *cb)
{
    int error = px_aio_error(cb);

    if (error == EINPROGRESS) {
        errno = EINVAL;
        return -1;
    }
    return cb->__return_value;
}

int px_aio_cancel(int fd, struct aiocb *cb)
{
    if (fcntl(fd, F_GETFD) < 0)
        return -1;
    if (cb != NULL)
        return px_aio_error(cb) == EINPROGRESS ? AIO_NOTCANCELED : AIO_ALLDONE;
    return AIO_ALLDONE;
}

/* Returns when at least one listed request has finished. */
int px_aio_suspend(const struct aiocb *const list[], int count, const struct timespec *timeout)
{
    struct timespec deadline;
    int result = 0;

    pthread_once(&once, init);
    if (timeout != NULL) {
        clock_gettime(CLOCK_MONOTONIC, &deadline);
        deadline.tv_sec += timeout->tv_sec;
        deadline.tv_nsec += timeout->tv_nsec;
        if (deadline.tv_nsec >= 1000000000L) {
            deadline.tv_sec++;
            deadline.tv_nsec -= 1000000000L;
        }
    }
    pthread_mutex_lock(&lock);
    for (;;) {
        int i = 0;

        while (i < count && (list[i] == NULL || px_aio_error(list[i]) == EINPROGRESS))
            i++;
        if (i < count)
            break;
        if (timeout == NULL) {
            pthread_cond_wait(&finished, &lock);
        } else if (pthread_cond_timedwait(&finished, &lock, &deadline) == ETIMEDOUT) {
            errno = EAGAIN;
            result = -1;
            break;
        }
    }
    pthread_mutex_unlock(&lock);
    return result;
}

int px_lio_listio(int mode, struct aiocb *restrict const list[restrict], int count,
                  struct sigevent *restrict event)
{
    struct group *g = NULL;
    int active = 0, failed = 0;

    if ((mode != LIO_WAIT && mode != LIO_NOWAIT) || count < 0) {
        errno = EINVAL;
        return -1;
    }
    for (int i = 0; i < count; i++)
        active += list[i] != NULL && list[i]->aio_lio_opcode != LIO_NOP;
    if (mode == LIO_NOWAIT && event != NULL && active > 0) {
        g = malloc(sizeof *g);
        if (g == NULL) {
            errno = EAGAIN;
            return -1;
        }
        *g = (struct group){active, *event, 1};
    } else if (mode == LIO_NOWAIT && event != NULL) {
        notify(event);
    }
    for (int i = 0; i < count; i++) {
        if (list[i] == NULL || list[i]->aio_lio_opcode == LIO_NOP)
            continue;
        if (start(list[i], list[i]->aio_lio_opcode == LIO_WRITE ? OP_WRITE : OP_READ, g) != 0) {
            failed = 1;
            if (g != NULL) {
                pthread_mutex_lock(&lock);
                int last = --g->left == 0;
                pthread_mutex_unlock(&lock);
                if (last) {
                    free(g);
                    g = NULL;
                }
            }
        }
    }
    if (mode == LIO_WAIT)
        for (int i = 0; i < count; i++) {
            const struct aiocb *one[1] = {list[i]};

            if (list[i] == NULL || list[i]->aio_lio_opcode == LIO_NOP)
                continue;
            while (px_aio_error(list[i]) == EINPROGRESS)
                px_aio_suspend(one, 1, NULL);
            failed |= px_aio_error(list[i]) != 0;
        }
    if (failed) {
        errno = EIO;
        return -1;
    }
    return 0;
}
