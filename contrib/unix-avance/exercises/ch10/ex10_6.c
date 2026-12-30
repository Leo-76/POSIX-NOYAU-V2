/* Ex. 10.6: parent and child alternately increment a counter kept in a file */
#include "apue.h"
static void bump(int fd, const char *who)
{
    long v = 0;
    if (pread(fd, &v, sizeof v, 0) != sizeof v)
        err_sys("pread");
    v++;
    if (pwrite(fd, &v, sizeof v, 0) != sizeof v)
        err_sys("pwrite");
    printf("%s: %ld\n", who, v);
    fflush(stdout);
}
int main(int argc, char *argv[])
{
    int n = argc > 1 ? atoi(argv[1]) : 5;
    char name[] = "/tmp/ex106XXXXXX";
    long zero = 0;
    int fd = mkstemp(name);
    if (fd < 0 || write(fd, &zero, sizeof zero) != sizeof zero)
        err_sys("setup");
    unlink(name);
    TELL_WAIT();
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork");
    for (int i = 0; i < n; i++) {
        if (pid > 0) {
            bump(fd, "parent");
            TELL_CHILD(pid);
            WAIT_CHILD();
        } else {
            WAIT_PARENT();
            bump(fd, "child");
            TELL_PARENT(getppid());
        }
    }
    if (pid > 0)
        waitpid(pid, NULL, 0);
    return 0;
}
