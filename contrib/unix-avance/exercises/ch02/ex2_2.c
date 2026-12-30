/* Ex. 2.2: which C types implement the primitive system data types here */
#include "apue.h"
#include <sys/resource.h>
#include <stdint.h>
#include <wchar.h>
#define NAME(t) _Generic((t)0, int:"int", unsigned:"unsigned int", long:"long", \
    unsigned long:"unsigned long", short:"short", unsigned short:"unsigned short", \
    long long:"long long", unsigned long long:"unsigned long long", \
    char:"char", signed char:"signed char", unsigned char:"unsigned char", default:"other")
#define P(t) printf("%-12s %2zu bytes  %s\n", #t, sizeof(t), NAME(t))
int main(void)
{
    P(clock_t); P(dev_t); P(gid_t); P(ino_t); P(mode_t); P(nlink_t); P(off_t); P(pid_t);
    P(ptrdiff_t); P(rlim_t); P(sig_atomic_t); P(size_t); P(ssize_t); P(time_t); P(uid_t); P(wchar_t);
    printf("%-12s %2zu bytes  structure (array of words)\n", "sigset_t", sizeof(sigset_t));
    return 0;
}
