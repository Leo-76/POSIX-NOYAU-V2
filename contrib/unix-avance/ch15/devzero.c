/* Fig 15.33: parent and child share memory mapped from /dev/zero */
#include "apue.h"
#include <sys/mman.h>
#define NLOOPS 1000
static int update(long *p) { return (int)(*p)++; }
int main(void)
{
    int fd = open("/dev/zero", O_RDWR);
    if (fd < 0)
        err_sys("open error");
    long *area = mmap(0, sizeof(long), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (area == MAP_FAILED)
        err_sys("mmap error");
    close(fd);
    TELL_WAIT();
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork error");
    for (int i = pid > 0 ? 0 : 1; i < NLOOPS; i += 2) {
        if (pid == 0)
            WAIT_PARENT();
        int got = update(area);
        if (got != i)
            err_quit("expected %d, got %d", i, got);
        if (pid > 0) {
            TELL_CHILD(pid);
            WAIT_CHILD();
        } else {
            TELL_PARENT(getppid());
        }
    }
    if (pid > 0) {
        waitpid(pid, NULL, 0);
        printf("final value %ld\n", *area);
    }
    return 0;
}
