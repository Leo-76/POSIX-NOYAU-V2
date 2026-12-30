/* signgam - POSIX.1-2024, <math.h> */
#include "px_math.h"

/* The sign of gamma(x) after lgamma. */
int px_signgam;

int *px_signgam_location(void)
{
    return &px_signgam;
}
