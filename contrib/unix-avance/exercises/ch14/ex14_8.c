/* Ex. 14.8: ROT-13 as a filter with asynchronous I/O */
#include "apue.h"
/*
 * Pipes and terminals ignore offsets, so only one request is in flight and the
 * output stays in order. For seekable files the offsets are tracked here,
 * because asynchronous requests do not move the file offset.
 */
#include <aio.h>
static ssize_t finish(struct aiocb *cb)
{
    const struct aiocb *list[1] = { cb };
    int e;
    while ((e = aio_error(cb)) == EINPROGRESS)
        aio_suspend(list, 1, NULL);
    ssize_t n = aio_return(cb);
    if (e != 0) err_exit(e, "asynchronous request");
    return n;
}
int main(void)
{
    static unsigned char buf[4096];
    off_t in = lseek(0, 0, SEEK_CUR), out = lseek(1, 0, SEEK_CUR);
    if (out >= 0 && (fcntl(1, F_GETFL) & O_APPEND))
        out = lseek(1, 0, SEEK_END);
    for (;;) {
        struct aiocb r = { .aio_fildes = 0, .aio_buf = buf, .aio_nbytes = sizeof buf,
                           .aio_offset = in < 0 ? 0 : in, .aio_sigevent.sigev_notify = SIGEV_NONE };
        if (aio_read(&r) < 0) err_sys("aio_read");
        ssize_t n = finish(&r);
        if (n == 0) break;
        if (in >= 0) in += n;
        for (ssize_t i = 0; i < n; i++) {
            unsigned char c = buf[i];
            if (c >= 'a' && c <= 'z') buf[i] = 'a' + (c - 'a' + 13) % 26;
            else if (c >= 'A' && c <= 'Z') buf[i] = 'A' + (c - 'A' + 13) % 26;
        }
        for (ssize_t done = 0; done < n; ) {
            struct aiocb w = { .aio_fildes = 1, .aio_buf = buf + done, .aio_nbytes = n - done,
                               .aio_offset = out < 0 ? 0 : out, .aio_sigevent.sigev_notify = SIGEV_NONE };
            if (aio_write(&w) < 0) err_sys("aio_write");
            ssize_t k = finish(&w);
            done += k;
            if (out >= 0) out += k;
        }
    }
    if (in >= 0) lseek(0, in, SEEK_SET);
    if (out >= 0) lseek(1, out, SEEK_SET);
    return 0;
}
