/* Fig 8.28: create a small process tree to be recorded by accounting */
#include "apue.h"
int main(void)
{
    pid_t pid;
#define SPAWN() do { if ((pid = fork()) < 0) err_sys("fork error"); } while (0)
    SPAWN(); if (pid != 0) { sleep(2); exit(2); }
    SPAWN(); if (pid != 0) { sleep(4); abort(); }
    SPAWN(); if (pid != 0) { execl("/bin/dd", "dd", "if=/etc/passwd", "of=/dev/null", (char *)0); exit(7); }
    SPAWN(); if (pid != 0) { sleep(8); exit(0); }
    sleep(6);
    kill(getpid(), SIGKILL);
    exit(6);
}
