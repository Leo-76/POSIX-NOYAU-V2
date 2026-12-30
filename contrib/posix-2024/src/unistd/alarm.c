/* alarm - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <sys/time.h>

unsigned px_alarm(unsigned seconds)
{
    struct itimerval new = {.it_value = {.tv_sec = seconds}}, old;

    setitimer(ITIMER_REAL, &new, &old);
    return (unsigned)old.it_value.tv_sec + (old.it_value.tv_usec != 0);
}
