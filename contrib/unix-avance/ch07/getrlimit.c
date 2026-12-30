/* Fig 7.16: print the resource limits */
#include "apue.h"
#include <sys/resource.h>
static void show(const char *name, int res)
{
    struct rlimit r;
    if (getrlimit(res, &r) < 0)
        err_sys("getrlimit error for %s", name);
    printf("%-18s ", name);
    if (r.rlim_cur == RLIM_INFINITY) printf("(infinite)  "); else printf("%10llu  ", (unsigned long long)r.rlim_cur);
    if (r.rlim_max == RLIM_INFINITY) printf("(infinite)\n"); else printf("%10llu\n", (unsigned long long)r.rlim_max);
}
#define SHOW(x) show(#x, x)
int main(void)
{
    SHOW(RLIMIT_AS); SHOW(RLIMIT_CORE); SHOW(RLIMIT_CPU); SHOW(RLIMIT_DATA);
    SHOW(RLIMIT_FSIZE); SHOW(RLIMIT_MEMLOCK); SHOW(RLIMIT_MSGQUEUE); SHOW(RLIMIT_NICE);
    SHOW(RLIMIT_NOFILE); SHOW(RLIMIT_NPROC); SHOW(RLIMIT_RSS); SHOW(RLIMIT_SIGPENDING);
    SHOW(RLIMIT_STACK);
    return 0;
}
