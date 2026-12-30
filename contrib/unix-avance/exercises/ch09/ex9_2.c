/* Ex. 9.2: a new session: group leader, no controlling terminal */
#include "apue.h"
int main(void)
{
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork");
    if (pid == 0) {
        if (setsid() < 0)
            err_sys("setsid");
        printf("pid %ld, group %ld, session %ld\n", (long)getpid(), (long)getpgrp(), (long)getsid(0));
        int fd = open("/dev/tty", O_RDWR);
        printf("open /dev/tty: %s\n", fd < 0 ? strerror(errno) : "still has a terminal!");
        exit(0);
    }
    waitpid(pid, NULL, 0);
    return 0;
}
