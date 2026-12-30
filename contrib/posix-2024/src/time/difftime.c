/* difftime - POSIX.1-2024, <time.h> */
#include "px_time.h"

double px_difftime(time_t end, time_t start)
{
    return (double)((long double)end - (long double)start);
}
