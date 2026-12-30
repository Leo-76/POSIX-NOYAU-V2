/* Fig 10.12: sigaddset, sigdelset and sigismember on a bit mask */
#include "apue.h"
typedef unsigned long long myset_t;
#define BAD(s) ((s) <= 0 || (s) >= 65)
static int my_add(myset_t *set, int signo)
{
    if (BAD(signo)) { errno = EINVAL; return -1; }
    *set |= 1ULL << (signo - 1);
    return 0;
}
static int my_del(myset_t *set, int signo)
{
    if (BAD(signo)) { errno = EINVAL; return -1; }
    *set &= ~(1ULL << (signo - 1));
    return 0;
}
static int my_ismember(const myset_t *set, int signo)
{
    if (BAD(signo)) { errno = EINVAL; return -1; }
    return (*set >> (signo - 1)) & 1;
}
int main(void)
{
    myset_t s = 0;
    my_add(&s, SIGINT);
    my_add(&s, SIGTERM);
    my_del(&s, SIGINT);
    printf("SIGINT %d, SIGTERM %d, bad %d\n", my_ismember(&s, SIGINT),
           my_ismember(&s, SIGTERM), my_ismember(&s, 100));
    return 0;
}
