/* Ex. 14.3: select on more than FD_SETSIZE descriptors */
#include "apue.h"
/* On Linux the kernel takes any size: allocate the bit array ourselves. */
#include <sys/resource.h>
#include <sys/select.h>
#define NFDS 2048
#define WB (8 * sizeof(unsigned long))
int main(void)
{
    struct rlimit rl;
    if (getrlimit(RLIMIT_NOFILE, &rl) < 0) err_sys("getrlimit");
    if (rl.rlim_cur < NFDS) {
        rl.rlim_cur = rl.rlim_max < NFDS ? rl.rlim_max : NFDS;
        setrlimit(RLIMIT_NOFILE, &rl);
    }
    int p[2], high = NFDS - 1;
    if (pipe(p) < 0 || dup2(p[0], high) != high) err_sys("need %d descriptors", NFDS);
    unsigned long set[NFDS / WB] = { 0 };
    set[high / WB] |= 1UL << (high % WB);
    if (write(p[1], "x", 1) != 1) err_sys("write");
    struct timeval tv = { 1, 0 };
    int n = select(NFDS, (fd_set *)(void *)set, NULL, NULL, &tv);
    printf("select on descriptor %d returned %d\n", high, n);
    return n != 1;
}
