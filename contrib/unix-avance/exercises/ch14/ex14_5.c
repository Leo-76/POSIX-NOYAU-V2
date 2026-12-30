/* Ex. 14.5: microsecond sleep with poll (millisecond resolution) and select */
#include "apue.h"
#include <poll.h>
static void sleep_us_poll(unsigned int usec) { poll(NULL, 0, (int)((usec + 999) / 1000)); }
static double took(void (*f)(unsigned int), unsigned int us)
{
    struct timespec a, b;
    clock_gettime(CLOCK_MONOTONIC, &a);
    f(us);
    clock_gettime(CLOCK_MONOTONIC, &b);
    return (b.tv_sec - a.tv_sec) * 1e6 + (b.tv_nsec - a.tv_nsec) / 1e3;
}
static void with_usleep(unsigned int us) { usleep(us); }
int main(void)
{
    printf("asked 1500 us: poll %.0f, select %.0f, usleep %.0f\n",
           took(sleep_us_poll, 1500), took(sleep_us, 1500), took(with_usleep, 1500));
    return 0;
}
