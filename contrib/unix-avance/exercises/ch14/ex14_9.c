/* Ex. 14.9: copying into one buffer versus writev, by size */
#include "apue.h"
#include <sys/uio.h>
static double run(int fd, int gather, char *a, char *b, size_t half, int loops)
{
    static char one[1 << 17];
    struct iovec iov[2] = { { a, half }, { b, half } };
    struct timespec s, e;
    clock_gettime(CLOCK_MONOTONIC, &s);
    for (int i = 0; i < loops; i++) {
        ssize_t n;
        if (gather)
            n = writev(fd, iov, 2);
        else {
            memcpy(one, a, half);
            memcpy(one + half, b, half);
            n = write(fd, one, 2 * half);
        }
        if (n != (ssize_t)(2 * half)) err_sys("write");
    }
    clock_gettime(CLOCK_MONOTONIC, &e);
    return (e.tv_sec - s.tv_sec) * 1e9 / loops + (double)(e.tv_nsec - s.tv_nsec) / loops;
}
int main(int argc, char *argv[])
{
    static char a[1 << 16], b[1 << 16];
    int loops = argc > 1 ? atoi(argv[1]) : 20000;
    int fd = open("/dev/null", O_WRONLY);
    if (fd < 0 || loops < 1) err_sys("open");
    for (size_t half = 64; half <= sizeof a; half *= 4)
        printf("%7zu bytes: copy+write %8.0f ns, writev %8.0f ns\n", 2 * half,
               run(fd, 0, a, b, half, loops), run(fd, 1, a, b, half, loops));
    return 0;
}
