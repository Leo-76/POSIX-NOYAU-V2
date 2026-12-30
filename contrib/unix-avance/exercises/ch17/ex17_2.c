/* Ex. 17.2: parent and child share a file table entry passed over a socket */
#include "apue.h"
int main(void)
{
    int sp[2];
    if (fd_pipe(sp) < 0) err_sys("fd_pipe");
    TELL_WAIT();
    pid_t pid = fork();
    if (pid < 0) err_sys("fork");
    if (pid == 0) {
        close(sp[0]);
        int fd = open("/etc/passwd", O_RDONLY);
        if (fd < 0 || send_fd(sp[1], fd) < 0) err_sys("send");
        for (int off = 10; off <= 20; off += 10) {
            WAIT_PARENT();
            if (lseek(fd, off, SEEK_SET) != off) err_sys("lseek");
            TELL_PARENT(getppid());
        }
        exit(0);
    }
    close(sp[1]);
    int fd = recv_fd(sp[0], write);
    if (fd < 0) err_quit("recv_fd");
    for (int i = 0; i < 2; i++) {
        TELL_CHILD(pid);
        WAIT_CHILD();
        printf("parent sees offset %ld\n", (long)lseek(fd, 0, SEEK_CUR));
    }
    waitpid(pid, NULL, 0);
    return 0;
}
