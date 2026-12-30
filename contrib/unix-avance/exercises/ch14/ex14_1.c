/* Ex. 14.1: can overlapping readers starve a writer? */
#include "apue.h"
int main(void)
{
    char name[] = "/tmp/ex141XXXXXX";
    int fd = mkstemp(name);
    if (fd < 0) err_sys("mkstemp");
    pid_t writer, r[2];
    if (read_lock(fd, 0, SEEK_SET, 0) < 0) err_sys("lock");
    if ((writer = fork()) == 0) {
        int w = open(name, O_RDWR);
        if (writew_lock(w, 0, SEEK_SET, 0) < 0) err_sys("writew_lock");
        _exit(0);
    }
    sleep_us(100000);                   /* the writer is now waiting */
    if ((r[0] = fork()) == 0) {
        int f = open(name, O_RDWR);
        _exit(read_lock(f, 0, SEEK_SET, 0) == 0 ? 0 : 1);
    }
    int status;
    waitpid(r[0], &status, 0);
    printf("new reader while a writer waits: %s\n",
           WEXITSTATUS(status) == 0 ? "granted (the writer can starve)" : "refused");
    un_lock(fd, 0, SEEK_SET, 0);
    waitpid(writer, NULL, 0);
    unlink(name);
    return 0;
}
