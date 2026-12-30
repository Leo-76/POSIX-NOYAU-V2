/* Fig 8.30: what a different nice value does to two counting loops */
#include "apue.h"
#include <sys/time.h>
static unsigned long long count;
static struct timeval end;
static void checktime(const char *who)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    if (tv.tv_sec > end.tv_sec || (tv.tv_sec == end.tv_sec && tv.tv_usec >= end.tv_usec)) {
        printf("%s count = %llu\n", who, count);
        exit(0);
    }
}
int main(int argc, char *argv[])
{
    int secs = argc > 2 ? atoi(argv[2]) : 3, adj = argc > 1 ? atoi(argv[1]) : 0;
    const char *who;
    printf("NZERO = %d\n", NZERO);
    fflush(stdout);
    gettimeofday(&end, NULL);
    end.tv_sec += secs;
    pid_t pid = fork();
    if (pid < 0)
        err_sys("fork failed");
    if (pid == 0) {
        who = "child ";
        errno = 0;
        if (nice(adj) == -1 && errno != 0)
            err_sys("child set scheduling priority");
    } else {
        who = "parent";
    }
    for (;;) {
        if (++count == 0)
            err_quit("%s counter wrap", who);
        checktime(who);
    }
}
