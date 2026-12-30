/* sleep - POSIX.1-2024, <unistd.h> */
#include "px_unistd.h"
#include <time.h>

/* Returns the unslept seconds if a signal interrupts the wait. */
unsigned px_sleep(unsigned seconds)
{
    struct timespec t = {.tv_sec = seconds};

    if (nanosleep(&t, &t) == 0)
        return 0;
    return (unsigned)t.tv_sec + (t.tv_nsec >= 500000000L);
}
