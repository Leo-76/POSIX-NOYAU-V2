/* Fig 14.12: does the system enforce mandatory locking? */
#include "apue.h"
/* Linux removed mandatory locks in 5.15: the expected answer is "advisory". */
int main(int argc, char *argv[])
{
    if (argc != 2)
        err_quit("usage: mandatory filename");
    int fd = open(argv[1], O_RDWR | O_CREAT | O_TRUNC, FILE_MODE);
    if (fd < 0 || write(fd, "abcdef", 6) != 6)
        err_sys("open/write error");
    struct stat st;
    if (fstat(fd, &st) < 0 || fchmod(fd, (st.st_mode & ~S_IXGRP) | S_ISGID) < 0)
        err_sys("fchmod error");
    TELL_WAIT();
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork error");
    if (pid > 0) {
        if (write_lock(fd, 0, SEEK_SET, 0) < 0)
            err_sys("write_lock error");
        TELL_CHILD(pid);
        waitpid(pid, NULL, 0);
    } else {
        char buf[3];
        WAIT_PARENT();
        set_fl(fd, O_NONBLOCK);
        if (read_lock(fd, 0, SEEK_SET, 0) != -1)
            err_sys("child: read_lock succeeded");
        printf("read_lock of already locked region returns %d (%s)\n", errno, strerror(errno));
        if (lseek(fd, 0, SEEK_SET) == -1)
            err_sys("lseek error");
        if (read(fd, buf, 2) < 0)
            err_ret("read failed (mandatory locking works)");
        else
            printf("read OK (advisory locking only), buf = %.2s\n", buf);
    }
    return 0;
}
