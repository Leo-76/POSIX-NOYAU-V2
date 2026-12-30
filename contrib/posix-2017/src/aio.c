/* <aio.h>: each request runs on its own host thread, using pread/pwrite. Requests on the same
 * descriptor are not ordered, and aio_cancel cannot stop a transfer that has started. */
#include <aio.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t done = PTHREAD_COND_INITIALIZER;
typedef struct Group { int left; struct sigevent ev; } Group;
typedef struct Request { struct aiocb *cb; int op; Group *group; struct Request *next; } Request;
enum { OP_READ, OP_WRITE, OP_SYNC, OP_DSYNC };
static Request *pending;
/* glibc keeps the status in the two members used here; only this file reads them */
#define STATUS(cb) ((cb)->__error_code)
#define RESULT(cb) ((cb)->__return_value)
typedef struct { void (*fn)(union sigval); union sigval value; } Call;
static void *call(void *p) { Call c = *(Call *)p; free(p); c.fn(c.value); return NULL; }
static void notify(const struct sigevent *ev) {
    if (ev->sigev_notify == SIGEV_SIGNAL && ev->sigev_signo) sigqueue(getpid(), ev->sigev_signo, ev->sigev_value);
    else if (ev->sigev_notify == SIGEV_THREAD && ev->sigev_notify_function) {
        Call *c = malloc(sizeof *c);
        pthread_t t;
        if (!c) return;
        *c = (Call){ev->sigev_notify_function, ev->sigev_value};
        if (pthread_create(&t, NULL, call, c)) free(c); else pthread_detach(t);
    }
}
static void *run(void *p) {
    Request *r = p;
    struct aiocb *cb = r->cb;
    ssize_t n;
    if (r->op == OP_READ) n = pread(cb->aio_fildes, (void *)cb->aio_buf, cb->aio_nbytes, cb->aio_offset);
    else if (r->op == OP_WRITE) n = fcntl(cb->aio_fildes, F_GETFL) & O_APPEND ? write(cb->aio_fildes, (void *)cb->aio_buf, cb->aio_nbytes) : pwrite(cb->aio_fildes, (void *)cb->aio_buf, cb->aio_nbytes, cb->aio_offset);
    else n = r->op == OP_SYNC ? fsync(cb->aio_fildes) : fdatasync(cb->aio_fildes);
    if (n < 0 && errno == ESPIPE) n = r->op == OP_READ ? read(cb->aio_fildes, (void *)cb->aio_buf, cb->aio_nbytes) : write(cb->aio_fildes, (void *)cb->aio_buf, cb->aio_nbytes);
    int err = n < 0 ? errno : 0;
    struct sigevent ev = cb->aio_sigevent, group_ev;
    int group_done = 0;
    pthread_mutex_lock(&lock);
    for (Request **q = &pending; *q; q = &(*q)->next) if (*q == r) { *q = r->next; break; }
    RESULT(cb) = n;
    STATUS(cb) = err;                      /* from here on the caller may reuse cb */
    if (r->group && !--r->group->left) { group_done = 1; group_ev = r->group->ev; free(r->group); }
    pthread_cond_broadcast(&done);
    pthread_mutex_unlock(&lock);
    free(r);
    notify(&ev);
    if (group_done) notify(&group_ev);
    return NULL;
}
static int submit(struct aiocb *cb, int op, Group *group) {
    if (fcntl(cb->aio_fildes, F_GETFL) < 0) return -1;
    if (cb->aio_reqprio < 0 || (op <= OP_WRITE && cb->aio_offset < 0)) { errno = EINVAL; return -1; }
    Request *r = malloc(sizeof *r);
    if (!r) { errno = EAGAIN; return -1; }
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    pthread_mutex_lock(&lock);
    *r = (Request){cb, op, group, pending};
    pending = r;
    STATUS(cb) = EINPROGRESS;
    pthread_t t;
    int err = pthread_create(&t, &attr, run, r);
    if (err) { pending = r->next; STATUS(cb) = err; RESULT(cb) = -1; free(r); }
    else if (group) group->left++;
    pthread_mutex_unlock(&lock);
    pthread_attr_destroy(&attr);
    if (err) { errno = EAGAIN; return -1; }
    return 0;
}
int aio_read(struct aiocb *cb) { return submit(cb, OP_READ, NULL); }
int aio_write(struct aiocb *cb) { return submit(cb, OP_WRITE, NULL); }
int aio_fsync(int op, struct aiocb *cb) {
    if (op != O_SYNC && op != O_DSYNC) { errno = EINVAL; return -1; }
    int fl = fcntl(cb->aio_fildes, F_GETFL);
    if (fl < 0 || (fl & O_ACCMODE) == O_RDONLY) { errno = EBADF; return -1; }
    /* operations queued before this one must finish first */
    pthread_mutex_lock(&lock);
    for (Request *r = pending; r;) {
        if (r->cb->aio_fildes == cb->aio_fildes) { pthread_cond_wait(&done, &lock); r = pending; }
        else r = r->next;
    }
    pthread_mutex_unlock(&lock);
    return submit(cb, op == O_SYNC ? OP_SYNC : OP_DSYNC, NULL);
}
int aio_error(const struct aiocb *cb) {
    pthread_mutex_lock(&lock);
    int e = STATUS(cb);
    pthread_mutex_unlock(&lock);
    return e;
}
ssize_t aio_return(struct aiocb *cb) { return RESULT(cb); }
int aio_cancel(int fd, struct aiocb *cb) {
    if (fcntl(fd, F_GETFL) < 0) return -1;
    if (cb && cb->aio_fildes != fd) { errno = EINVAL; return -1; }
    int busy = 0;
    pthread_mutex_lock(&lock);
    for (Request *r = pending; r; r = r->next) if (r->cb->aio_fildes == fd && (!cb || r->cb == cb)) busy = 1;
    pthread_mutex_unlock(&lock);
    return busy ? AIO_NOTCANCELED : AIO_ALLDONE;
}
int aio_suspend(const struct aiocb *const list[], int n, const struct timespec *timeout) {
    struct timespec until;
    if (timeout) {
        clock_gettime(CLOCK_REALTIME, &until);
        until.tv_sec += timeout->tv_sec;
        until.tv_nsec += timeout->tv_nsec;
        if (until.tv_nsec >= 1000000000) until.tv_nsec -= 1000000000, until.tv_sec++;
    }
    pthread_mutex_lock(&lock);
    for (;;) {
        for (int i = 0; i < n; i++) if (list[i] && STATUS(list[i]) != EINPROGRESS) { pthread_mutex_unlock(&lock); return 0; }
        int err = timeout ? pthread_cond_timedwait(&done, &lock, &until) : pthread_cond_wait(&done, &lock);
        if (err == ETIMEDOUT) break;
    }
    pthread_mutex_unlock(&lock);
    errno = EAGAIN;
    return -1;
}
int lio_listio(int mode, struct aiocb *const list[restrict], int n, struct sigevent *restrict ev) {
    if ((mode != LIO_WAIT && mode != LIO_NOWAIT) || n < 0) { errno = EINVAL; return -1; }
    Group *g = NULL;
    if (mode == LIO_NOWAIT && ev) {
        if (!(g = malloc(sizeof *g))) { errno = EAGAIN; return -1; }
        *g = (Group){1, *ev};                 /* the extra count is dropped after submitting */
    }
    int failed = 0;
    for (int i = 0; i < n; i++) {
        struct aiocb *cb = list[i];
        if (!cb || cb->aio_lio_opcode == LIO_NOP) continue;
        if (cb->aio_lio_opcode != LIO_READ && cb->aio_lio_opcode != LIO_WRITE) { STATUS(cb) = EINVAL; RESULT(cb) = -1; failed = 1; }
        else if (submit(cb, cb->aio_lio_opcode == LIO_READ ? OP_READ : OP_WRITE, g)) { STATUS(cb) = errno; RESULT(cb) = -1; failed = 1; }
    }
    if (g) {
        pthread_mutex_lock(&lock);
        int last = !--g->left;
        struct sigevent e = g->ev;
        if (last) free(g);
        pthread_mutex_unlock(&lock);
        if (last) notify(&e);
    }
    if (mode == LIO_WAIT)
        for (int i = 0; i < n; i++) {
            struct aiocb *cb = list[i];
            if (!cb || cb->aio_lio_opcode == LIO_NOP) continue;
            const struct aiocb *one[1] = {cb};
            aio_suspend(one, 1, NULL);
            if (aio_error(cb)) failed = 1;
        }
    if (failed) { errno = EIO; return -1; }
    return 0;
}
