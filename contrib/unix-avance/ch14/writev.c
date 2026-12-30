/* Fig 14.22/14.23: header plus body with writev versus two writes */
#include "apue.h"
#include <sys/uio.h>
int main(int argc, char *argv[])
{
    static char hdr[100], data[200];
    int loops = argc > 1 ? atoi(argv[1]) : 100000;
    int fd = open("/dev/null", O_WRONLY);
    if (fd < 0)
        err_sys("open error");
    struct iovec iov[2] = { { hdr, sizeof hdr }, { data, sizeof data } };
    for (int mode = 0; mode < 2; mode++) {
        struct timespec a, b;
        clock_gettime(CLOCK_MONOTONIC, &a);
        for (int i = 0; i < loops; i++) {
            if (mode == 0) {
                if (write(fd, hdr, sizeof hdr) < 0 || write(fd, data, sizeof data) < 0)
                    err_sys("write");
            } else if (writev(fd, iov, 2) != sizeof hdr + sizeof data) {
                err_sys("writev");
            }
        }
        clock_gettime(CLOCK_MONOTONIC, &b);
        printf("%-10s %.3f s\n", mode ? "writev" : "two writes",
               (b.tv_sec - a.tv_sec) + (b.tv_nsec - a.tv_nsec) / 1e9);
    }
    return 0;
}
