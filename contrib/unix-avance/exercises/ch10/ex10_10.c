/* Ex. 10.10: drift of a sleep loop, and how to stay on the minute */
#include "apue.h"
/* ex10_10 [seconds [iterations [-a]]]   -a sleeps until absolute deadlines */
int main(int argc, char *argv[])
{
    int period = argc > 1 ? atoi(argv[1]) : 60, n = argc > 2 ? atoi(argv[2]) : -1;
    int absolute = argc > 3;
    struct timespec next;
    clock_gettime(CLOCK_REALTIME, &next);
    for (int i = 1; n < 0 || i <= n; i++) {
        if (absolute) {
            next.tv_sec += period;
            while (clock_nanosleep(CLOCK_REALTIME, TIMER_ABSTIME, &next, NULL) == EINTR)
                ;
        } else {
            sleep(period);
        }
        if (i % 5 == 0) {
            struct timespec t;
            clock_gettime(CLOCK_REALTIME, &t);
            printf("tm_sec = %d, ns = %09ld\n", localtime(&t.tv_sec)->tm_sec, t.tv_nsec);
            fflush(stdout);
        }
    }
    return 0;
}
