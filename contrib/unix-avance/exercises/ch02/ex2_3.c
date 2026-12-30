/* Ex. 2.3: a usable descriptor limit when sysconf says LONG_MAX */
#include "apue.h"
#include <sys/resource.h>
static long limit_of_fds(void)
{
    long n = sysconf(_SC_OPEN_MAX);
    if (n >= 0 && n != LONG_MAX)
        return n;
    struct rlimit rl;
    if (getrlimit(RLIMIT_NOFILE, &rl) < 0)
        err_sys("getrlimit");
    return rl.rlim_cur == RLIM_INFINITY ? 1024 : (long)rl.rlim_cur;
}
int main(void)
{
    printf("open max = %ld\n", limit_of_fds());
    return 0;
}
