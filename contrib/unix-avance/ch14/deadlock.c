/* Fig 14.7: the kernel detects a record lock deadlock (EDEADLK) */
#include "apue.h"
static void lockabyte(const char *who, int fd, off_t off)
{
    if (writew_lock(fd, off, SEEK_SET, 1) < 0)
        err_sys("%s: writew_lock error", who);
    printf("%s: got the lock, byte %lld\n", who, (long long)off);
    fflush(stdout);
}
int main(void)
{
    char name[] = "/tmp/templockXXXXXX";
    int fd = mkstemp(name);
    if (fd < 0 || write(fd, "ab", 2) != 2)
        err_sys("can't create %s", name);
    unlink(name);
    TELL_WAIT();
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork error");
    if (pid == 0) {
        lockabyte("child", fd, 0);
        TELL_PARENT(getppid());
        WAIT_PARENT();
        lockabyte("child", fd, 1);
    } else {
        lockabyte("parent", fd, 1);
        TELL_CHILD(pid);
        WAIT_CHILD();
        lockabyte("parent", fd, 0);
        waitpid(pid, NULL, 0);
    }
    return 0;
}
