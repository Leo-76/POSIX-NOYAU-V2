/* Fig 14.21: the same filter with several asynchronous requests in flight */
#include "apue.h"
/* rot13aio infile outfile */
#include <aio.h>
#define BSZ 4096
#define NBUF 8
enum state { UNUSED, READING, WRITING };
static struct slot { enum state op; int last; struct aiocb cb; unsigned char data[BSZ]; } slot[NBUF];

static unsigned char rot(unsigned char c)
{
    if (c >= 'a' && c <= 'z') return 'a' + (c - 'a' + 13) % 26;
    if (c >= 'A' && c <= 'Z') return 'A' + (c - 'A' + 13) % 26;
    return c;
}
int main(int argc, char *argv[])
{
    if (argc != 3)
        err_quit("usage: rot13aio infile outfile");
    int in = open(argv[1], O_RDONLY), out = open(argv[2], O_RDWR | O_CREAT | O_TRUNC, FILE_MODE);
    struct stat st;
    if (in < 0 || out < 0 || fstat(in, &st) < 0)
        err_sys("open error");
    const struct aiocb *list[NBUF] = { NULL };
    for (int i = 0; i < NBUF; i++) {
        slot[i].cb.aio_buf = slot[i].data;
        slot[i].cb.aio_sigevent.sigev_notify = SIGEV_NONE;
    }
    off_t off = 0;
    int numop = 0;
    for (;;) {
        for (int i = 0; i < NBUF; i++) {
            struct slot *s = &slot[i];
            if (s->op == UNUSED) {
                if (off >= st.st_size)
                    continue;
                s->cb.aio_fildes = in;
                s->cb.aio_offset = off;
                s->cb.aio_nbytes = BSZ;
                off += BSZ;
                s->last = off >= st.st_size;
                if (aio_read(&s->cb) < 0)
                    err_sys("aio_read failed");
                s->op = READING;
                list[i] = &s->cb;
                numop++;
                continue;
            }
            int e = aio_error(&s->cb);
            if (e == EINPROGRESS)
                continue;
            if (e != 0)
                err_exit(e, "asynchronous request failed");
            ssize_t n = aio_return(&s->cb);
            if (s->op == READING) {
                if (n != BSZ && !s->last)
                    err_quit("short read (%zd/%d)", n, BSZ);
                for (ssize_t j = 0; j < n; j++)
                    s->data[j] = rot(s->data[j]);
                s->cb.aio_fildes = out;
                s->cb.aio_nbytes = (size_t)n;
                if (aio_write(&s->cb) < 0)
                    err_sys("aio_write failed");
                s->op = WRITING;
            } else {
                if (n != (ssize_t)s->cb.aio_nbytes)
                    err_quit("short write (%zd)", n);
                list[i] = NULL;
                s->op = UNUSED;
                numop--;
            }
        }
        if (numop == 0) {
            if (off >= st.st_size)
                break;
        } else if (aio_suspend(list, NBUF, NULL) < 0 && errno != EINTR) {
            err_sys("aio_suspend failed");
        }
    }
    struct aiocb sync = { .aio_fildes = out, .aio_sigevent.sigev_notify = SIGEV_NONE };
    if (aio_fsync(O_SYNC, &sync) < 0)
        err_sys("aio_fsync failed");
    const struct aiocb *one[1] = { &sync };
    while (aio_error(&sync) == EINPROGRESS)
        aio_suspend(one, 1, NULL);
    if (aio_return(&sync) < 0)
        err_sys("fsync failed");
    return 0;
}
