/* Ex. 3.2: dup2 without fcntl, using only dup and close */
#include "apue.h"
static int my_dup2(int fd, int fd2)
{
    long max = open_max();
    if (fd2 < 0 || fd2 >= max) { errno = EBADF; return -1; }
    int probe = dup(fd);                /* validates fd before touching fd2 */
    if (probe < 0)
        return -1;
    if (fd == fd2) { close(probe); return fd2; }
    close(fd2);
    if (probe == fd2)
        return fd2;
    /* dup returns the lowest free slot: fill up until we reach fd2 */
    int n = 0, cap = 16, got = probe, *held = malloc(cap * sizeof *held);
    while (held != NULL && got >= 0 && got != fd2) {
        if (n == cap) {
            int *p = realloc(held, (cap *= 2) * sizeof *held);
            if (p == NULL) break;
            held = p;
        }
        held[n++] = got;
        got = dup(fd);
    }
    int e = errno;
    while (n > 0)
        close(held[--n]);
    free(held);
    if (got != fd2) {
        if (got >= 0) close(got);
        errno = e;
        return -1;
    }
    return fd2;
}
int main(void)
{
    if (my_dup2(1, 20) != 20)
        err_sys("my_dup2");
    if (write(20, "written through descriptor 20\n", 30) != 30)
        err_sys("write");
    printf("bad source: %d\n", my_dup2(99, 5));
    printf("same: %d\n", my_dup2(1, 1));
    return 0;
}
