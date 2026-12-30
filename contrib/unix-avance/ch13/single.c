/* Fig 13.6: only one copy of a daemon, through a record lock */
#include "apue.h"
int main(int argc, char *argv[])
{
    const char *path = argc > 1 ? argv[1] : "/var/run/single.pid";
    int fd = open(path, O_RDWR | O_CREAT, FILE_MODE);
    if (fd < 0)
        err_sys("can't open %s", path);
    if (lockfile(fd) < 0) {
        if (errno == EACCES || errno == EAGAIN) {
            fprintf(stderr, "already running\n");
            return 1;
        }
        err_sys("can't lock %s", path);
    }
    char buf[32];
    int n = snprintf(buf, sizeof buf, "%ld\n", (long)getpid());
    if (ftruncate(fd, 0) < 0 || write(fd, buf, n) != n)
        err_sys("can't write pid");
    printf("running as %s", buf);
    fflush(stdout);
    sleep(argc > 2 ? atoi(argv[2]) : 2);
    return 0;
}
